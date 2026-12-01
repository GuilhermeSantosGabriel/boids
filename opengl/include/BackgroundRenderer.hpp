#pragma once

#include "Shader.hpp"

class BackgroundRenderer {
public:
    BackgroundRenderer();
    ~BackgroundRenderer();

    void draw(float time);

private:
    Shader shader_;
    unsigned int VAO_ = 0;
    unsigned int VBO_ = 0;
};