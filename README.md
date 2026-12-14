# LGDL
Lae's Graphical Debugging Library - 2d devtools using C++ 23 and OpenGL


Ownership: the GL context owns all GPU resources. Renderer creates them during Initialize() and never deletes them (the user can create resources through the renderer after initialization but before the main loop); they die with the context. All other structs hold IDs only and are freely copyable.