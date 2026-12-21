#include "cx/gui/backend/opengl.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace cx::gui::gl {

namespace {

// ---- the few GL types and constants we need (so no GL header is required)
using GLenum = unsigned int;
using GLuint = unsigned int;
using GLint = int;
using GLsizei = int;
using GLboolean = unsigned char;
using GLchar = char;
using GLsizeiptr = std::ptrdiff_t;
using GLbitfield = unsigned int;

constexpr GLenum GL_TEXTURE_2D = 0x0DE1, GL_BLEND = 0x0BE2, GL_CULL_FACE = 0x0B44, GL_DEPTH_TEST = 0x0B71,
                 GL_SCISSOR_TEST = 0x0C11, GL_STENCIL_TEST = 0x0B90, GL_SRC_ALPHA = 0x0302, GL_ONE_MINUS_SRC_ALPHA = 0x0303,
                 GL_ONE = 1, GL_ARRAY_BUFFER = 0x8892, GL_ELEMENT_ARRAY_BUFFER = 0x8893, GL_STREAM_DRAW = 0x88E0,
                 GL_FLOAT = 0x1406, GL_UNSIGNED_BYTE = 0x1401, GL_UNSIGNED_INT = 0x1405, GL_TRIANGLES = 4,
                 GL_VERTEX_SHADER = 0x8B31, GL_FRAGMENT_SHADER = 0x8B30, GL_COMPILE_STATUS = 0x8B81,
                 GL_LINK_STATUS = 0x8B82, GL_INFO_LOG_LENGTH = 0x8B84, GL_R8 = 0x8229, GL_RED = 0x1903,
                 GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800, GL_TEXTURE_WRAP_S = 0x2802,
                 GL_TEXTURE_WRAP_T = 0x2803, GL_NEAREST = 0x2600, GL_LINEAR = 0x2601, GL_CLAMP_TO_EDGE = 0x812F,
                 GL_UNPACK_ALIGNMENT = 0x0CF5, GL_UNPACK_ROW_LENGTH = 0x0CF2, GL_VIEWPORT = 0x0BA2, GL_SCISSOR_BOX = 0x0C10,
                 GL_CURRENT_PROGRAM = 0x8B8D, GL_VERTEX_ARRAY_BINDING = 0x85B5, GL_ARRAY_BUFFER_BINDING = 0x8894,
                 GL_ACTIVE_TEXTURE = 0x84E0, GL_TEXTURE0 = 0x84C0, GL_TEXTURE_BINDING_2D = 0x8069,
                 GL_BLEND_SRC_RGB = 0x80C9, GL_BLEND_DST_RGB = 0x80C8, GL_BLEND_SRC_ALPHA = 0x80CB,
                 GL_BLEND_DST_ALPHA = 0x80CA, GL_BLEND_EQUATION_RGB = 0x8009, GL_BLEND_EQUATION_ALPHA = 0x883D,
                 GL_FUNC_ADD = 0x8006, GL_COLOR_WRITEMASK = 0x0C23, GL_FALSE = 0, GL_TRUE = 1, GL_NO_ERROR = 0;

#define CX_GUI_GL_FUNCS(X)                                                                                  \
    X(void, glGenVertexArrays, GLsizei, GLuint*)                                                          \
    X(void, glBindVertexArray, GLuint)                                                                    \
    X(void, glDeleteVertexArrays, GLsizei, const GLuint*)                                                 \
    X(void, glGenBuffers, GLsizei, GLuint*)                                                               \
    X(void, glBindBuffer, GLenum, GLuint)                                                                 \
    X(void, glBufferData, GLenum, GLsizeiptr, const void*, GLenum)                                        \
    X(void, glDeleteBuffers, GLsizei, const GLuint*)                                                      \
    X(GLuint, glCreateShader, GLenum)                                                                     \
    X(void, glShaderSource, GLuint, GLsizei, const GLchar* const*, const GLint*)                          \
    X(void, glCompileShader, GLuint)                                                                      \
    X(void, glGetShaderiv, GLuint, GLenum, GLint*)                                                        \
    X(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)                                       \
    X(void, glDeleteShader, GLuint)                                                                       \
    X(GLuint, glCreateProgram)                                                                            \
    X(void, glAttachShader, GLuint, GLuint)                                                               \
    X(void, glLinkProgram, GLuint)                                                                        \
    X(void, glGetProgramiv, GLuint, GLenum, GLint*)                                                       \
    X(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei*, GLchar*)                                      \
    X(void, glDeleteProgram, GLuint)                                                                      \
    X(void, glUseProgram, GLuint)                                                                         \
    X(GLint, glGetUniformLocation, GLuint, const GLchar*)                                                 \
    X(void, glUniform1i, GLint, GLint)                                                                    \
    X(void, glUniform4f, GLint, float, float, float, float)                                               \
    X(void, glEnableVertexAttribArray, GLuint)                                                            \
    X(void, glVertexAttribPointer, GLuint, GLint, GLenum, GLboolean, GLsizei, const void*)                \
    X(void, glGenTextures, GLsizei, GLuint*)                                                              \
    X(void, glBindTexture, GLenum, GLuint)                                                                \
    X(void, glTexImage2D, GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*)     \
    X(void, glTexParameteri, GLenum, GLenum, GLint)                                                       \
    X(void, glDeleteTextures, GLsizei, const GLuint*)                                                     \
    X(void, glActiveTexture, GLenum)                                                                      \
    X(void, glEnable, GLenum)                                                                             \
    X(void, glDisable, GLenum)                                                                            \
    X(GLboolean, glIsEnabled, GLenum)                                                                     \
    X(void, glBlendFuncSeparate, GLenum, GLenum, GLenum, GLenum)                                          \
    X(void, glBlendEquationSeparate, GLenum, GLenum)                                                      \
    X(void, glColorMask, GLboolean, GLboolean, GLboolean, GLboolean)                                      \
    X(void, glScissor, GLint, GLint, GLsizei, GLsizei)                                                    \
    X(void, glViewport, GLint, GLint, GLsizei, GLsizei)                                                   \
    X(void, glDrawElements, GLenum, GLsizei, GLenum, const void*)                                         \
    X(void, glGetIntegerv, GLenum, GLint*)                                                                \
    X(void, glGetBooleanv, GLenum, GLboolean*)                                                            \
    X(void, glPixelStorei, GLenum, GLint)                                                                 \
    X(GLenum, glGetError)

struct Fn {
#define X(ret, name, ...) ret (*name)(__VA_ARGS__) = nullptr;
    CX_GUI_GL_FUNCS(X)
#undef X
};

const char* kVertex = R"(
layout(location = 0) in vec2 a_pos;
layout(location = 1) in vec2 a_uv;
layout(location = 2) in vec4 a_col;
uniform vec4 u_xf;  // xy = scale, zw = offset: window coordinates -> clip space
out vec2 v_uv;
out vec4 v_col;
void main() {
    v_uv = a_uv;
    v_col = a_col;
    gl_Position = vec4(a_pos * u_xf.xy + u_xf.zw, 0.0, 1.0);
}
)";

// The atlas is a single 8-bit channel: it only carries coverage (alpha). Solid shapes sample a white texel.
const char* kFragment = R"(
uniform sampler2D u_tex;
in vec2 v_uv;
in vec4 v_col;
out vec4 o_color;
void main() {
    o_color = v_col * vec4(1.0, 1.0, 1.0, texture(u_tex, v_uv).r);
}
)";

// Everything we change, so it can be put back.
struct SavedState {
    GLint program = 0, vao = 0, array_buffer = 0, active_texture = 0, texture = 0;
    GLint viewport[4] = {}, scissor_box[4] = {};
    GLint blend_src_rgb = 0, blend_dst_rgb = 0, blend_src_a = 0, blend_dst_a = 0, blend_eq_rgb = 0, blend_eq_a = 0;
    GLboolean blend = 0, cull = 0, depth = 0, scissor = 0, stencil = 0;
    GLboolean color_mask[4] = {};
};

}  // namespace

struct Renderer::Impl {
    Fn f;
    std::string error;
    bool ready = false;
    GLuint program = 0, vao = 0, vbo = 0, ebo = 0, atlas = 0;
    GLint loc_xf = -1, loc_tex = -1;
    uint32_t atlas_version = 0;
    int atlas_w = 0, atlas_h = 0;
    bool linear = false;
    std::vector<uint8_t> scratch;

    bool load(GetProc get) {
#define X(ret, name, ...)                                                    \
    f.name = reinterpret_cast<decltype(f.name)>(get(#name));                 \
    if (!f.name) {                                                           \
        error = std::string("missing OpenGL function: ") + #name;            \
        return false;                                                        \
    }
        CX_GUI_GL_FUNCS(X)
#undef X
        return true;
    }

    GLuint compile(GLenum type, const std::string& src) {
        GLuint s = f.glCreateShader(type);
        const GLchar* p = src.c_str();
        f.glShaderSource(s, 1, &p, nullptr);
        f.glCompileShader(s);
        GLint ok = 0;
        f.glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            GLint len = 0;
            f.glGetShaderiv(s, GL_INFO_LOG_LENGTH, &len);
            std::string log((size_t)std::max(len, 1), '\0');
            f.glGetShaderInfoLog(s, len, nullptr, log.data());
            error = std::string(type == GL_VERTEX_SHADER ? "vertex" : "fragment") + " shader: " + log.c_str();
            f.glDeleteShader(s);
            return 0;
        }
        return s;
    }

    void save(SavedState& s) {
        f.glGetIntegerv(GL_CURRENT_PROGRAM, &s.program);
        f.glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &s.vao);
        f.glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &s.array_buffer);
        f.glGetIntegerv(GL_ACTIVE_TEXTURE, &s.active_texture);
        f.glActiveTexture(GL_TEXTURE0);
        f.glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.texture);
        f.glGetIntegerv(GL_VIEWPORT, s.viewport);
        f.glGetIntegerv(GL_SCISSOR_BOX, s.scissor_box);
        f.glGetIntegerv(GL_BLEND_SRC_RGB, &s.blend_src_rgb);
        f.glGetIntegerv(GL_BLEND_DST_RGB, &s.blend_dst_rgb);
        f.glGetIntegerv(GL_BLEND_SRC_ALPHA, &s.blend_src_a);
        f.glGetIntegerv(GL_BLEND_DST_ALPHA, &s.blend_dst_a);
        f.glGetIntegerv(GL_BLEND_EQUATION_RGB, &s.blend_eq_rgb);
        f.glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &s.blend_eq_a);
        s.blend = f.glIsEnabled(GL_BLEND);
        s.cull = f.glIsEnabled(GL_CULL_FACE);
        s.depth = f.glIsEnabled(GL_DEPTH_TEST);
        s.scissor = f.glIsEnabled(GL_SCISSOR_TEST);
        s.stencil = f.glIsEnabled(GL_STENCIL_TEST);
        f.glGetBooleanv(GL_COLOR_WRITEMASK, s.color_mask);
    }

    void restore(const SavedState& s) {
        f.glUseProgram((GLuint)s.program);
        f.glBindVertexArray((GLuint)s.vao);
        f.glBindBuffer(GL_ARRAY_BUFFER, (GLuint)s.array_buffer);
        f.glActiveTexture(GL_TEXTURE0);
        f.glBindTexture(GL_TEXTURE_2D, (GLuint)s.texture);
        f.glActiveTexture((GLenum)s.active_texture);
        f.glViewport(s.viewport[0], s.viewport[1], s.viewport[2], s.viewport[3]);
        f.glScissor(s.scissor_box[0], s.scissor_box[1], s.scissor_box[2], s.scissor_box[3]);
        f.glBlendEquationSeparate((GLenum)s.blend_eq_rgb, (GLenum)s.blend_eq_a);
        f.glBlendFuncSeparate((GLenum)s.blend_src_rgb, (GLenum)s.blend_dst_rgb, (GLenum)s.blend_src_a, (GLenum)s.blend_dst_a);
        auto set = [&](GLenum cap, GLboolean on) { on ? f.glEnable(cap) : f.glDisable(cap); };
        set(GL_BLEND, s.blend);
        set(GL_CULL_FACE, s.cull);
        set(GL_DEPTH_TEST, s.depth);
        set(GL_SCISSOR_TEST, s.scissor);
        set(GL_STENCIL_TEST, s.stencil);
        f.glColorMask(s.color_mask[0], s.color_mask[1], s.color_mask[2], s.color_mask[3]);
    }

    void uploadAtlas(const FontAtlas& a) {
        f.glBindTexture(GL_TEXTURE_2D, atlas);  // always: the draw needs it bound even when nothing changed
        if (atlas_version == a.version() && atlas_w == a.width() && atlas_h == a.height()) return;
        GLint align = 4, row = 0;
        f.glGetIntegerv(GL_UNPACK_ALIGNMENT, &align);
        f.glGetIntegerv(GL_UNPACK_ROW_LENGTH, &row);
        f.glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        f.glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        f.glTexImage2D(GL_TEXTURE_2D, 0, (GLint)GL_R8, a.width(), a.height(), 0, GL_RED, GL_UNSIGNED_BYTE, a.pixels());
        f.glPixelStorei(GL_UNPACK_ALIGNMENT, align);
        f.glPixelStorei(GL_UNPACK_ROW_LENGTH, row);
        atlas_version = a.version();
        atlas_w = a.width();
        atlas_h = a.height();
    }
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}
Renderer::~Renderer() { shutdown(); }
bool Renderer::ready() const { return impl_->ready; }
const std::string& Renderer::error() const { return impl_->error; }

bool Renderer::init(GetProc get_proc, const Options& opts) {
    Impl& m = *impl_;
    shutdown();
    m.error.clear();
    if (!get_proc) {
        m.error = "no GL function loader";
        return false;
    }
    if (!m.load(get_proc)) return false;
    Fn& f = m.f;
    m.linear = opts.linear_filter;

    std::string version = opts.glsl_version ? opts.glsl_version : "#version 330 core";
    bool es = version.find(" es") != std::string::npos;
    // ES: vertex shaders default to highp (keep it: positions must stay exact); fragment shaders need a declaration.
    std::string vheader = version + "\n";
    std::string fheader = version + "\n" + (es ? "precision highp float;\nprecision mediump sampler2D;\n" : "");
    GLuint vs = m.compile(GL_VERTEX_SHADER, vheader + kVertex);
    if (!vs) return false;
    GLuint fs = m.compile(GL_FRAGMENT_SHADER, fheader + kFragment);
    if (!fs) {
        f.glDeleteShader(vs);
        return false;
    }
    m.program = f.glCreateProgram();
    f.glAttachShader(m.program, vs);
    f.glAttachShader(m.program, fs);
    f.glLinkProgram(m.program);
    f.glDeleteShader(vs);
    f.glDeleteShader(fs);
    GLint ok = 0;
    f.glGetProgramiv(m.program, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint len = 0;
        f.glGetProgramiv(m.program, GL_INFO_LOG_LENGTH, &len);
        std::string log((size_t)std::max(len, 1), '\0');
        f.glGetProgramInfoLog(m.program, len, nullptr, log.data());
        m.error = std::string("link: ") + log.c_str();
        f.glDeleteProgram(m.program);
        m.program = 0;
        return false;
    }
    m.loc_xf = f.glGetUniformLocation(m.program, "u_xf");
    m.loc_tex = f.glGetUniformLocation(m.program, "u_tex");

    // Our own VAO and buffers. Created while saving/restoring the bindings we disturb.
    SavedState st;
    m.save(st);
    f.glGenVertexArrays(1, &m.vao);
    f.glGenBuffers(1, &m.vbo);
    f.glGenBuffers(1, &m.ebo);
    f.glGenTextures(1, &m.atlas);
    f.glBindVertexArray(m.vao);
    f.glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    f.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);  // stays attached to the VAO
    f.glEnableVertexAttribArray(0);
    f.glEnableVertexAttribArray(1);
    f.glEnableVertexAttribArray(2);
    f.glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(DrawVert), (const void*)offsetof(DrawVert, pos));
    f.glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, (GLsizei)sizeof(DrawVert), (const void*)offsetof(DrawVert, uv));
    f.glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, (GLsizei)sizeof(DrawVert), (const void*)offsetof(DrawVert, col));
    f.glBindTexture(GL_TEXTURE_2D, m.atlas);
    GLint filter = (GLint)(m.linear ? GL_LINEAR : GL_NEAREST);
    f.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    f.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    f.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, (GLint)GL_CLAMP_TO_EDGE);
    f.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, (GLint)GL_CLAMP_TO_EDGE);
    m.restore(st);
    m.ready = true;
    return true;
}

void Renderer::shutdown() {
    Impl& m = *impl_;
    if (m.ready || m.program || m.vao) {
        if (m.f.glDeleteProgram) {
            if (m.program) m.f.glDeleteProgram(m.program);
            if (m.vao) m.f.glDeleteVertexArrays(1, &m.vao);
            if (m.vbo) m.f.glDeleteBuffers(1, &m.vbo);
            if (m.ebo) m.f.glDeleteBuffers(1, &m.ebo);
            if (m.atlas) m.f.glDeleteTextures(1, &m.atlas);
        }
    }
    m.program = m.vao = m.vbo = m.ebo = m.atlas = 0;
    m.atlas_version = 0;
    m.atlas_w = m.atlas_h = 0;
    m.ready = false;
}

void Renderer::render(const DrawData& d, const FontAtlas& atlas, int fb_w, int fb_h) {
    Impl& m = *impl_;
    if (!m.ready || fb_w <= 0 || fb_h <= 0 || d.vtx.empty() || d.cmds.empty()) return;
    if (d.display_size.x <= 0.f || d.display_size.y <= 0.f) return;
    Fn& f = m.f;

    SavedState st;
    m.save(st);

    f.glEnable(GL_BLEND);
    f.glBlendEquationSeparate(GL_FUNC_ADD, GL_FUNC_ADD);
    // Straight alpha for colour; destination alpha accumulates, so transparent framebuffers composite correctly.
    f.glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    f.glDisable(GL_CULL_FACE);
    f.glDisable(GL_DEPTH_TEST);
    f.glDisable(GL_STENCIL_TEST);
    f.glEnable(GL_SCISSOR_TEST);
    f.glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    f.glViewport(0, 0, fb_w, fb_h);

    f.glUseProgram(m.program);
    f.glUniform4f(m.loc_xf, 2.f / d.display_size.x, -2.f / d.display_size.y, -1.f, 1.f);
    f.glUniform1i(m.loc_tex, 0);
    f.glActiveTexture(GL_TEXTURE0);
    m.uploadAtlas(atlas);  // binds our texture on unit 0

    f.glBindVertexArray(m.vao);
    f.glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    f.glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(d.vtx.size() * sizeof(DrawVert)), d.vtx.data(), GL_STREAM_DRAW);
    f.glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ebo);
    f.glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(d.idx.size() * sizeof(uint32_t)), d.idx.data(), GL_STREAM_DRAW);

    const float sx = (float)fb_w / d.display_size.x, sy = (float)fb_h / d.display_size.y;
    for (const DrawCmd& c : d.cmds) {
        if (c.idx_count == 0) continue;
        int x0 = std::clamp((int)std::lround(c.clip.min.x * sx), 0, fb_w);
        int x1 = std::clamp((int)std::lround(c.clip.max.x * sx), 0, fb_w);
        int y0 = std::clamp((int)std::lround(c.clip.min.y * sy), 0, fb_h);
        int y1 = std::clamp((int)std::lround(c.clip.max.y * sy), 0, fb_h);
        if (x1 <= x0 || y1 <= y0) continue;
        f.glScissor(x0, fb_h - y1, x1 - x0, y1 - y0);  // GL's origin is bottom-left
        f.glDrawElements(GL_TRIANGLES, (GLsizei)c.idx_count, GL_UNSIGNED_INT, (const void*)((size_t)c.idx_offset * sizeof(uint32_t)));
    }

    m.restore(st);
}

}  // namespace cx::gui::gl
