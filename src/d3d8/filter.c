/* The present pass: CRT and VHS filters plus the enhanced-graphics stages, drawn over the frame instead of the plain
 * blit. One fullscreen quad, GLSL 1.20 because the port's context is OpenGL 2.1. The source's row 0 is the frame's
 * top, and the quad's texture coordinates already sample it the way the blit does, so nothing is flipped here.
 *
 * Enhanced graphics (sh4.ini grade= / fxaa= / sharp=, Options > Enhanced graphics) run before the CRT/VHS branch:
 * `fxaa` is a five-tap edge-aware blend, `sharp` an unsharp mask, and `grade` 1/2 a cinematic or vivid colour grade.
 * mode 0 with those stages on is a pass-through pass, which is how they work with filter=0. */
#include "filter.h"
#include "../rt/rt.h"

/* Desktop GL uses GLSL 1.20; Android has OpenGL ES 2.0, which needs the ES version header and a float precision. */
#ifdef __ANDROID__
#define FILTER_PRE_VS "#version 100\nprecision highp float;\n"
#define FILTER_PRE_FS "#version 100\nprecision mediump float;\n"
#else
#define FILTER_PRE_VS "#version 120\n"
#define FILTER_PRE_FS "#version 120\n"
#endif

static GLuint prog;
static GLint u_src = -1, u_mode = -1, u_time = -1, u_size = -1, u_grade = -1, u_fxaa = -1, u_sharp = -1, u_bright = -1;
static int state;  /* 0 = not tried, 1 = ready, -1 = failed */

static const char *vs_src =
    FILTER_PRE_VS
    "attribute vec4 aPos;\n"
    "varying vec2 vUv;\n"
    "void main() {\n"
    "    vUv = aPos.zw;\n"
    "    gl_Position = vec4(aPos.xy, 0.0, 1.0);\n"
    "}\n";

static const char *fs_src =
    FILTER_PRE_FS
    "varying vec2 vUv;\n"
    "uniform sampler2D src;\n"
    "uniform int mode;\n"
    "uniform int grade;\n"
    "uniform int fxaa;\n"
    "uniform int sharp;\n"
    "uniform float bright;\n"
    "uniform float seconds;\n"
    "uniform vec4 size;\n"
    "float hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }\n"
    "float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }\n"
    "void main() {\n"
    "    vec2 texel = 1.0 / size.xy;\n"
    "    vec3 c = texture2D(src, vUv).rgb;\n"
    "    vec3 n = texture2D(src, vUv + vec2(0.0, texel.y)).rgb;\n"
    "    vec3 s = texture2D(src, vUv - vec2(0.0, texel.y)).rgb;\n"
    "    vec3 e = texture2D(src, vUv + vec2(texel.x, 0.0)).rgb;\n"
    "    vec3 w = texture2D(src, vUv - vec2(texel.x, 0.0)).rgb;\n"
    "    if (fxaa == 1) {\n"
    "        /* Five-tap edge smoothing: only pixels on a local contrast edge are blended, so flat art stays sharp. */\n"
    "        float lc = luma(c), ln = luma(n), ls = luma(s), le = luma(e), lw = luma(w);\n"
    "        float hi = max(max(ln, ls), max(le, lw));\n"
    "        float lo = min(min(ln, ls), min(le, lw));\n"
    "        if (hi - lo > 0.10) c = (c * 2.0 + n + s + e + w) / 6.0;\n"
    "    }\n"
    "    if (sharp == 1) {\n"
    "        vec3 blur = (n + s + e + w) * 0.25;\n"
    "        c = clamp(c + (c - blur) * 0.45, 0.0, 1.0);\n"
    "    }\n"
    "    if (grade == 1) {\n"
    "        /* Cinematic: slightly muted, a little more contrast, warm shadows. */\n"
    "        c = mix(vec3(luma(c)), c, 0.90);\n"
    "        c = (c - 0.5) * 1.07 + 0.5;\n"
    "        c += vec3(0.010, 0.006, -0.004);\n"
    "    } else if (grade == 2) {\n"
    "        /* Vivid: more colour, a touch of contrast. */\n"
    "        c = mix(vec3(luma(c)), c, 1.18);\n"
    "        c = (c - 0.5) * 1.06 + 0.5;\n"
    "    }\n"
    "    vec2 d = vUv - 0.5;\n"
    "    float scan = 0.80 + 0.20 * sin(vUv.y * size.y * 3.14159265);\n"
    "    if (mode == 1) {\n"
    "        /* CRT: scanlines, a warm tube, and the corners darker. */\n"
    "        c *= scan * (1.0 - 0.38 * dot(d, d)) * vec3(1.05, 1.0, 0.90);\n"
    "    } else if (mode == 2) {\n"
    "        /* VHS: the colour is a hair out of line, and the tape has grain and a slow roll. */\n"
    "        float off = 0.0011 * sin(vUv.y * 52.0 + seconds * 2.0);\n"
    "        float r = texture2D(src, vUv + vec2(off, 0.0)).r;\n"
    "        float g = texture2D(src, vUv).g;\n"
    "        float b = texture2D(src, vUv - vec2(off, 0.0)).b;\n"
    "        c = vec3(r, g, b);\n"
    "        c += (hash(vUv * size.xy + seconds) - 0.5) * 0.07;\n"
    "        c *= scan * (1.0 - 0.30 * dot(d, d));\n"
    "        c *= 0.96 + 0.04 * sin(vUv.y * 9.0 - seconds * 3.0);\n"
    "    }\n"
    "    gl_FragColor = vec4(clamp(c * bright, 0.0, 1.0), 1.0);\n"
    "}\n";

static GLuint compile(GLenum type, const char *src, const char *what) {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[800];
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        rt_log("filter: %s shader failed: %s", what, log);
        glDeleteShader(s);
        return 0;
    }
    return s;
}

int filter_init(void) {
    if (state) return state > 0;
    state = -1;
    GLuint vs = compile(GL_VERTEX_SHADER, vs_src, "vertex"), fs = compile(GL_FRAGMENT_SHADER, fs_src, "fragment");
    if (!vs || !fs) return 0;
    prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glBindAttribLocation(prog, 0, "aPos");
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[800];
        glGetProgramInfoLog(prog, sizeof log, NULL, log);
        rt_log("filter: link failed: %s", log);
        glDeleteProgram(prog);
        return 0;
    }
    u_src = glGetUniformLocation(prog, "src");
    u_mode = glGetUniformLocation(prog, "mode");
    u_time = glGetUniformLocation(prog, "seconds");
    u_size = glGetUniformLocation(prog, "size");
    u_grade = glGetUniformLocation(prog, "grade");
    u_fxaa = glGetUniformLocation(prog, "fxaa");
    u_sharp = glGetUniformLocation(prog, "sharp");
    u_bright = glGetUniformLocation(prog, "bright");
    state = 1;
    rt_log("filter: ready");
    return 1;
}

void filter_draw(GLuint src, int mode, float seconds, int grade, int fxaa, int sharp, float bright) {
    if (!filter_init() || !src) return;
    if (mode < 0) mode = 0;
    GLint vp[4];
    glGetIntegerv(GL_VIEWPORT, vp);
    if (vp[2] <= 0 || vp[3] <= 0) return;
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_STENCIL_TEST);
    glUseProgram(prog);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, src);
    glUniform1i(u_src, 0);
    glUniform1i(u_mode, mode);
    glUniform1i(u_grade, grade);
    glUniform1i(u_fxaa, fxaa != 0);
    glUniform1i(u_sharp, sharp != 0);
    glUniform1f(u_bright, bright);
    glUniform1f(u_time, seconds);
    glUniform4f(u_size, (float)vp[2], (float)vp[3], 0.0f, 0.0f);
    static const float quad[] = {-1, -1, 0, 0, 1, -1, 1, 0, -1, 1, 0, 1, 1, 1, 1, 1};
    for (int r = 1; r < 16; r++) glDisableVertexAttribArray((GLuint)r);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 16, quad);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glUseProgram(0);
}
