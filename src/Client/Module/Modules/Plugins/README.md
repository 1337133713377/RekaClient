# Plugins

Modules that take nothing from the memory of the game: they are drawn over its picture, and only ask Windows for what they show. They work on every version of the game, even one that came out this morning.

There are three kinds:

- **A line of text** only needs `getDisplayValue()`: see `Battery` in `SystemPlugins.hpp`. Its index is between 80 and 97, and no other module uses it.
- **A drawing that the player moves** is an `Overlay`: see `FpsGraph`. Its index is 81, or 98 and more.
- **A drawing over the whole screen** is a `Decoration`: see `RgbBorder`.

Then add it to `Manager.cpp` with the `Basic` level.

The keys and the clicks arrive on the thread of the window, and the drawing happens on another one: what a key does must only leave a mark, in a `std::atomic`, that the next picture finds. What is slow goes to `BackgroundTasks`.
