#pragma once

// Общее состояние между модулями.
namespace showcase {
    // true с момента начала анимации конца уровня до рестарта.
    // Ставится в NoEnd.cpp, читается в Hitboxes.cpp (трейл перестаёт писаться).
    inline bool g_levelEnding = false;
}
