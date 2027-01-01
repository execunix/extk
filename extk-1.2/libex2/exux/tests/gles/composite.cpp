/*
 * Copyright (C) 2007 C.H Park <execunix@gmail.com>
 * SPDX-License-Identifier:     MPL-2.0
 */

// Optional offscreen check. The pbuffer never presents to a native window.
#include <exsurface.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {
constexpr int width = 96, height = 64;
const ExRect hole(7, 8, 48, 32);
const ExRect badge(35, 17, 38, 18);

void check(bool ok, const char* label)
{
    if (!ok) {
        std::fprintf(stderr, "%s failed (EGL %#x)\n", label, eglGetError());
        std::exit(2);
    }
}

GLuint shader(GLenum type, const char* source)
{
    GLuint id = glCreateShader(type);
    glShaderSource(id, 1, &source, nullptr);
    glCompileShader(id);
    GLint ok = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024]{};
        glGetShaderInfoLog(id, sizeof(log), nullptr, log);
        std::fprintf(stderr, "%s\n", log);
    }
    check(ok, "compile shader");
    return id;
}

GLuint program()
{
    // A full-screen triangle. Convert the canvas's top-left BGRA bytes to RGBA.
    GLuint vertex = shader(GL_VERTEX_SHADER, R"(#version 300 es
        void main() {
            vec2 v = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
            gl_Position = vec4(2. * v - 1., 0., 1.);
        })");
    GLuint fragment = shader(GL_FRAGMENT_SHADER, R"(#version 300 es
        precision highp float;
        uniform highp sampler2D gui;
        out vec4 color;
        void main() {
            ivec2 p = ivec2(gl_FragCoord.xy);
            p.y = textureSize(gui, 0).y - 1 - p.y;
            color = texelFetch(gui, p, 0).bgra;
        })");
    GLuint id = glCreateProgram();
    glAttachShader(id, vertex);
    glAttachShader(id, fragment);
    glLinkProgram(id);
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    GLint ok = 0;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024]{};
        glGetProgramInfoLog(id, sizeof(log), nullptr, log);
        std::fprintf(stderr, "%s\n", log);
    }
    check(ok, "link program");
    return id;
}

void background(void*, ExCanvas* canvas, const ExWgtRes*, const ExRegion* damage)
{
    ExglCtx& gl = canvas->gc();
    if (!gl.saveDraw()) return;
    gl.identityMatrix();
    gl.clip(damage);
    gl.set_source_rgb(0., 0., 0.);
    gl.paint();
    gl.gc()->setOperator(ExglOperator::Clear);
    gl.rectangle(hole.x, hole.y, hole.w, hole.h);
    gl.fill();
    gl.restoreDraw();
}

int upload(ExWindow& window)
{
    ExRegion painted;
    window.render(painted);
    const auto& fbo = window.canvas->fbo;
    check(fbo.bpp == 32 && fbo.bpl % 4 == 0 && fbo.bpl >= width * 4, "ARGB32 stride");
    glPixelStorei(GL_UNPACK_ROW_LENGTH, fbo.bpl / 4);
    int pixels = 0;
    for (int i = 0; i < painted.n_boxes; ++i) {
        const auto& box = painted.boxes[i];
        check(ExBox(0, 0, width, height).contain(box), "damage bounds");
        glTexSubImage2D(GL_TEXTURE_2D, 0, box.l, box.t, box.width(), box.height(),
                        GL_RGBA, GL_UNSIGNED_BYTE, fbo.bits + box.t * fbo.bpl + box.l * 4);
        pixels += box.width() * box.height();
    }
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    return pixels;
}

bool composite(int frame, bool green, int uploaded)
{
    const int blue = frame % 2 ? 64 : 255;
    glClearColor(0.f, 0.f, blue / 255.f, 1.f);
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLubyte data[height][width][4];
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, data);
    if (const GLenum err = glGetError()) {
        std::fprintf(stderr, "frame %d GL error %#x\n", frame, err);
        return false;
    }
    int wrong = 0, maxDiff = 0;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const bool label = badge.contain(x, y);
            const int ref[] = {label && !green ? 128 : 0, label && green ? 128 : 0,
                               hole.contain(x, y) ? (label ? (blue * 127 + 127) / 255 : blue) : 0, 255};
            int diff = 0;
            for (int j = 0; j < 4; ++j) {
                diff = std::max(diff, std::abs(data[height - 1 - y][x][j] - ref[j]));
            }
            maxDiff = std::max(maxDiff, diff);
            wrong += diff > 1;
        }
    }
    const int expected = frame == 0 ? width * height : frame == 2 ? badge.w * badge.h : 0;
    std::printf("frame=%d gui_upload=%d expected=%d wrong_gt1=%d/%d max_diff=%d\n",
                frame, uploaded, expected, wrong, width * height, maxDiff);
    return wrong == 0 && uploaded == expected;
}
}

int main()
{
    const uint32 argb = 1;
    check(*reinterpret_cast<const uint8*>(&argb) == 1, "little-endian BGRA");
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    EGLint major, minor;
    check(eglInitialize(display, &major, &minor), "eglInitialize");
    check(eglBindAPI(EGL_OPENGL_ES_API), "eglBindAPI");
    const EGLint cfg[] = {EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
                          EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
    EGLConfig config;
    EGLint count;
    check(eglChooseConfig(display, cfg, &config, 1, &count) && count == 1, "choose config");
    const EGLint ctx[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx);
    check(context != EGL_NO_CONTEXT, "EGL context");
    const EGLint buf[] = {EGL_WIDTH, width, EGL_HEIGHT, height, EGL_NONE};
    EGLSurface target = eglCreatePbufferSurface(display, config, buf);
    check(target != EGL_NO_SURFACE && eglMakeCurrent(display, target, target, context), "pbuffer");
    std::printf("EGL %d.%d  %s  %s\n", major, minor, glGetString(GL_VERSION), glGetString(GL_RENDERER));
    GLuint id = program();
    glUseProgram(id);
    glUniform1i(glGetUniformLocation(id, "gui"), 0);
    glViewport(0, 0, width, height);
    glDisable(GL_DITHER);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, width, height);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    ExWindow window;
    window.init("composite", width, height);
    window.canvas = new ExCanvas;
    check(window.canvas->init(&window), "canvas");
    window.drawFunc = ExDrawFunc(background, static_cast<void*>(nullptr));
    ExSurface label;
    label.init(&window, "badge", &badge);
    const auto producer = label.producer();
    bool ok = true;
    for (int frame = 0; frame < 4; ++frame) {
        const bool green = frame >= 2;
        const bool changed = frame % 2 == 0;
        if (changed) {
            check(producer.publish(badge.w, badge.h, [green](ExImage* image) {
                ExglCtx* const gc = ExglCtx::create(image);
                if (!gc) return false;
                gc->setOperator(ExglOperator::Source);
                gc->setSourceRgba(!green, green, 0., .5);
                gc->paint();
                const bool complete = ExglCtx::statusOf(gc) == ExglStatus::Ok;
                ExglCtx::destroy(gc);
                return complete;
            }), "publish badge");
        }
        check(label.present() == changed, "present badge");
        ok &= composite(frame, green, upload(window));
    }
    window.destroy();
    glDeleteTextures(1, &texture);
    glDeleteProgram(id);
    eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    eglDestroySurface(display, target);
    eglDestroyContext(display, context);
    eglTerminate(display);
    return ok ? 0 : 1;
}
