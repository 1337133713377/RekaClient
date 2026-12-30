# Plugins

Modules that take nothing from the memory of the game: they are drawn over its picture, and only ask Windows for what they show. They work on every version of the game, even one that came out this morning.

A new one that shows a line of text only needs `getDisplayValue()`: see `Battery` in `SystemPlugins.hpp`. Then add it to `Manager.cpp` with the `Basic` level, and with an index between 80 and 99 that no other module uses.
