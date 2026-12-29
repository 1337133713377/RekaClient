#pragma once

#include <initializer_list>
#include <span>
#include <vector>

#include <d3d11.h>
#include <d3dcommon.h>
#include <winrt/base.h>

/// A pixel shader drawn over a whole Direct3D 11 picture: the base of the blur, the depth of field...
///
/// The shader only receives SV_Position. Its constants are in b0, a linear sampler in s0 and a point sampler in s1.
/// Everything is created at the first use. The compiled code outlives the device: compiling takes long enough to freeze
/// the game for a moment.
class ScreenShader {
public:
    enum Blend {
        Replace, ///< The result takes the place of the picture
        Mix,     ///< The result goes over the picture. Its colour must already be multiplied by its alpha
    };

    ScreenShader(const char* name, const char* source, Blend blend = Replace);

    ScreenShader(const ScreenShader&) = delete;
    ScreenShader& operator=(const ScreenShader&) = delete;

    /// Draws on the target. Returns false when it is not possible. Needs SwapchainHook::useDirect3D11().
    template <typename Constants>
    bool draw(ID3D11RenderTargetView* target, std::initializer_list<ID3D11ShaderResourceView*> inputs,
              const Constants& constants) {
        static_assert(sizeof(Constants) % 16 == 0, "Direct3D only accepts multiples of 16 bytes");
        return draw(target, std::span(inputs.begin(), inputs.size()), &constants, sizeof(Constants));
    }

    bool draw(ID3D11RenderTargetView* target, std::span<ID3D11ShaderResourceView* const> inputs, const void* constants,
              UINT constantsSize);

    /// Lets go of the Direct3D 11 objects of all the shaders. They are created again when needed.
    static void releaseAll();

private:
    bool prepare(UINT constantsSize);
    static bool prepareShared();

    const char* name;
    const char* source;
    Blend blend;
    bool failed = false;

    winrt::com_ptr<ID3DBlob> code;
    winrt::com_ptr<ID3D11PixelShader> shader;
    winrt::com_ptr<ID3D11Buffer> buffer;

    static inline std::vector<ScreenShader*> all;
};

/// A texture the shaders can draw in, then read.
struct ShaderTexture {
    winrt::com_ptr<ID3D11Texture2D> texture;
    winrt::com_ptr<ID3D11RenderTargetView> target;
    winrt::com_ptr<ID3D11ShaderResourceView> view;

    /// Makes the texture as large as this one, and with the same format.
    bool prepareLike(ID3D11Texture2D* model);
    void reset();
};
