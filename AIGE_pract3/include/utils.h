#pragma once
#include <raylib.h>
#include <vector>
#include <utility>

Vector2 moveInput();

float GetRandomFloat(float min, float max);

template <typename T>
void swap_and_pop(std::vector<T>& vec, int index) {
    vec[index] = std::move(vec.back());
    vec.pop_back();
}
