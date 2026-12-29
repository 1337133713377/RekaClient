#include "../../../Engine.hpp"

#include <chrono>
#include <filesystem>
#include <memory>
#include <unordered_map>
#include <utility>

#include <d3d12.h>

#include <Assets/Assets.hpp>
#include <Client/Client.hpp>
#include <Client/Hook/Hooks/Render/DirectX/DXGI/SwapchainHook.hpp>
#include <Utils/Memory/Memory.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include <imgui/stb.h>
#undef STB_IMAGE_IMPLEMENTATION

namespace {
	struct DecodedImage {
		int width = 0;
		int height = 0;
		std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels{nullptr, &stbi_image_free}; ///< Four bytes each
	};

	/// Commands that send one image to the graphics card. They are kept until it has executed them.
	struct ImageUpload {
		winrt::com_ptr<ID3D12CommandAllocator> allocator;
		winrt::com_ptr<ID3D12GraphicsCommandList> commands;
		winrt::com_ptr<ID3D12Resource> buffer;
		UINT64 fenceValue = 0;
	};

	struct LoadedImage {
		ImTextureID id = 0; ///< 0 when the image cannot be used
		winrt::com_ptr<ID3D11ShaderResourceView> view;
		winrt::com_ptr<ID3D12Resource> texture;
		ImageUpload upload;
	};

	/// Copies the images beside the work of the game, so that nobody has to wait. DirectX 12 only.
	struct ImageUploadQueue {
		winrt::com_ptr<ID3D12CommandQueue> queue;
		winrt::com_ptr<ID3D12Fence> fence;
		UINT64 lastValue = 0;
	};

	std::unordered_map<int, LoadedImage> loadedImages;
	ImageUploadQueue imageUploads;

	DecodedImage decodeImage(const void* bytes, const size_t size) {
		DecodedImage image;
		if (!bytes || size == 0) return image;
		int channels = 0;
		image.pixels.reset(stbi_load_from_memory(static_cast<const stbi_uc*>(bytes), static_cast<int>(size), &image.width,
												 &image.height, &channels, 4));
		return image;
	}

	DecodedImage decodeImageResource(const int id, const LPCTSTR type) {
		HRSRC resource = FindResource(Client::currentModule, MAKEINTRESOURCE(id), type);
		HGLOBAL handle = resource ? LoadResource(Client::currentModule, resource) : nullptr;
		return handle ? decodeImage(LockResource(handle), SizeofResource(Client::currentModule, resource)) : DecodedImage{};
	}

	bool sendImageDX11(const DecodedImage& image, LoadedImage& loaded) {
		ID3D11Device* device = SwapchainHook::d3d11Device.get();
		if (!device) return false;

		const CD3D11_TEXTURE2D_DESC description(DXGI_FORMAT_R8G8B8A8_UNORM, image.width, image.height, 1, 1,
												D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_IMMUTABLE);
		const D3D11_SUBRESOURCE_DATA content{image.pixels.get(), static_cast<UINT>(image.width) * 4, 0};
		winrt::com_ptr<ID3D11Texture2D> texture;
		if (FAILED(device->CreateTexture2D(&description, &content, texture.put())) ||
			FAILED(device->CreateShaderResourceView(texture.get(), nullptr, loaded.view.put())))
			return false;

		loaded.id = reinterpret_cast<ImTextureID>(loaded.view.get());
		return true;
	}

	bool startImageUploads(ID3D12Device* device) {
		if (imageUploads.fence) return true;

		D3D12_COMMAND_QUEUE_DESC description{};
		description.Type = D3D12_COMMAND_LIST_TYPE_COPY;
		imageUploads.queue = nullptr;
		return SUCCEEDED(device->CreateCommandQueue(&description, IID_PPV_ARGS(imageUploads.queue.put()))) &&
			   SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(imageUploads.fence.put())));
	}

	bool sendImageDX12(const DecodedImage& image, const int slot, LoadedImage& loaded) {
		ID3D12Device* device = SwapchainHook::d3d12Device5.get();
		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle{};
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle{};
		if (!device || !SwapchainHook::AllocateImageDescriptor(slot, &cpuHandle, &gpuHandle) || !startImageUploads(device))
			return false;

		D3D12_RESOURCE_DESC description{};
		description.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		description.Width = image.width;
		description.Height = image.height;
		description.DepthOrArraySize = 1;
		description.MipLevels = 1;
		description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		description.SampleDesc.Count = 1;

		D3D12_PLACED_SUBRESOURCE_FOOTPRINT layout{};
		D3D12_RESOURCE_DESC bufferDescription{};
		device->GetCopyableFootprints(&description, 0, 1, 0, &layout, nullptr, nullptr, &bufferDescription.Width);
		bufferDescription.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		bufferDescription.Height = 1;
		bufferDescription.DepthOrArraySize = 1;
		bufferDescription.MipLevels = 1;
		bufferDescription.SampleDesc.Count = 1;
		bufferDescription.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		// In the common state, a texture can be written by the copy and then read by the shaders without any barrier.
		ImageUpload& upload = loaded.upload;
		D3D12_HEAP_PROPERTIES onCard{}, shared{};
		onCard.Type = D3D12_HEAP_TYPE_DEFAULT;
		shared.Type = D3D12_HEAP_TYPE_UPLOAD;
		if (FAILED(device->CreateCommittedResource(&onCard, D3D12_HEAP_FLAG_NONE, &description,
												   D3D12_RESOURCE_STATE_COMMON, nullptr,
												   IID_PPV_ARGS(loaded.texture.put()))) ||
			FAILED(device->CreateCommittedResource(&shared, D3D12_HEAP_FLAG_NONE, &bufferDescription,
												   D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
												   IID_PPV_ARGS(upload.buffer.put()))) ||
			FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_COPY, IID_PPV_ARGS(upload.allocator.put()))) ||
			FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_COPY, upload.allocator.get(), nullptr,
											 IID_PPV_ARGS(upload.commands.put()))))
			return false;

		void* mapped = nullptr;
		constexpr D3D12_RANGE nothingToRead{0, 0};
		if (FAILED(upload.buffer->Map(0, &nothingToRead, &mapped))) return false;
		const size_t rowSize = static_cast<size_t>(image.width) * 4;
		for (int row = 0; row < image.height; ++row)
			std::memcpy(static_cast<std::byte*>(mapped) + static_cast<size_t>(row) * layout.Footprint.RowPitch,
						image.pixels.get() + row * rowSize, rowSize);
		upload.buffer->Unmap(0, nullptr);

		D3D12_TEXTURE_COPY_LOCATION source{}, destination{};
		source.pResource = upload.buffer.get();
		source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		source.PlacedFootprint = layout;
		destination.pResource = loaded.texture.get();
		destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		upload.commands->CopyTextureRegion(&destination, 0, 0, 0, &source, nullptr);
		if (FAILED(upload.commands->Close())) return false;

		ID3D12CommandList* lists[] = {upload.commands.get()};
		imageUploads.queue->ExecuteCommandLists(1, lists);
		upload.fenceValue = ++imageUploads.lastValue;
		if (FAILED(imageUploads.queue->Signal(imageUploads.fence.get(), upload.fenceValue))) return false;

		device->CreateShaderResourceView(loaded.texture.get(), nullptr, cpuHandle);
		loaded.id = gpuHandle.ptr;
		return true;
	}

	/// False while the graphics card is still copying the image, and for an image that cannot be used.
	bool isImageReady(LoadedImage& image) {
		if (image.upload.commands) {
			if (imageUploads.fence->GetCompletedValue() < image.upload.fenceValue) return false;
			image.upload = {};
		}
		return image.id != 0;
	}

	/// Loads the image the first time it is needed. Opening the menu asks for dozens of them at once, so they are spread
	/// over a few frames instead of freezing the game.
	template <typename Decode>
	LoadedImage* findImage(const int slot, Decode&& decode) {
		using Clock = std::chrono::steady_clock;
		constexpr auto limitPerFrame = std::chrono::milliseconds(3);

		if (const auto known = loadedImages.find(slot); known != loadedImages.end())
			return isImageReady(known->second) ? &known->second : nullptr;

		static int frame = -1;
		static Clock::duration spent{};
		if (std::exchange(frame, ImGui::GetFrameCount()) != ImGui::GetFrameCount()) spent = {};
		if (spent > limitPerFrame) return nullptr;

		const auto start = Clock::now();
		LoadedImage& loaded = loadedImages[slot];
		const DecodedImage decoded = decode();
		if (!decoded.pixels ||
			!(SwapchainHook::isDX12 ? sendImageDX12(decoded, slot, loaded) : sendImageDX11(decoded, loaded))) {
			Logger::warn("The image {} cannot be shown", slot);
			loaded = {};
		}
		spent += Clock::now() - start;
		return isImageReady(loaded) ? &loaded : nullptr;
	}

	template <typename Decode>
	void drawImage(const int slot, D2D1_RECT_F rect, const bool followsScroll, const ImColor color, Decode&& decode,
				   const ImVec2 from = ImVec2(0, 0), const ImVec2 to = ImVec2(1, 1)) {
		const auto* withoutIcons = Client::settings.getSettingByName<bool>("noicons");
		if (withoutIcons && withoutIcons->value) return;

		float offset = 0;
		if (FlarialGUI::isInScrollView && followsScroll) offset += FlarialGUI::scrollpos;
		if (FlarialGUI::shouldAdditionalY) offset += FlarialGUI::additionalY[FlarialGUI::additionalIndex];
		rect.top += offset;
		rect.bottom += offset;
		if (FlarialGUI::isInScrollView && !FlarialGUI::isRectInRect(FlarialGUI::ScrollViewRect, rect)) return;

		if (const LoadedImage* image = findImage(slot, std::forward<Decode>(decode)))
			ImGui::GetBackgroundDrawList()->AddImage(image->id, ImVec2(rect.left, rect.top), ImVec2(rect.right, rect.bottom),
													 from, to, color);
	}

	/// The images that have a name instead of a number come after those of our own files.
	int slotOf(const std::string& name) {
		static std::unordered_map<std::string, int> slots;
		return slots.try_emplace(name, MAX_IMAGE_ID + 1 + static_cast<int>(slots.size())).first->second;
	}
}

void FlarialGUI::image(const int resourceId, const D2D1_RECT_F rect, const LPCTSTR type, const bool shouldadd,
	const ImColor col) {
	drawImage(resourceId, rect, shouldadd, col, [&] { return decodeImageResource(resourceId, type); });
}

void FlarialGUI::image(const std::string& imageName, const D2D1_RECT_F rect) {
	drawImage(slotOf(imageName), rect, true, IM_COL32_WHITE, [&] {
		const auto bytes = Memory::readFile(std::filesystem::path(Utils::getClientPath()) / to_wide(imageName));
		return decodeImage(bytes.data(), bytes.size());
	});
}

void FlarialGUI::picture(const std::string& name, const Cosmetics::Image& image, const D2D1_RECT_F rect, const ImVec2 from,
	const ImVec2 to, const ImColor color) {
	drawImage(slotOf(name), rect, true, color, [&] {
		DecodedImage copy;
		const size_t size = image.pixels.size() * sizeof(Cosmetics::Rgba);
		copy.pixels.reset(static_cast<stbi_uc*>(STBI_MALLOC(size))); // Freed like the others
		if (!copy.pixels) return copy;
		std::memcpy(copy.pixels.get(), image.pixels.data(), size);
		copy.width = image.width;
		copy.height = image.height;
		return copy;
	}, from, to);
}

void FlarialGUI::ReleaseImages() {
	// The graphics card must not lose an image it is still copying.
	if (imageUploads.fence && imageUploads.fence->GetCompletedValue() < imageUploads.lastValue) {
		if (const HANDLE copied = CreateEventW(nullptr, FALSE, FALSE, nullptr)) {
			if (SUCCEEDED(imageUploads.fence->SetEventOnCompletion(imageUploads.lastValue, copied)))
				WaitForSingleObject(copied, 1000);
			CloseHandle(copied);
		}
	}
	loadedImages.clear();
	imageUploads = {};
}
