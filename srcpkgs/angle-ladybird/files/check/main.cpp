#include <EGL/egl.h>
#include <GLES2/gl2.h>

int main()
{
    auto error = eglGetError();
    (void)glGetError();
    return error == EGL_SUCCESS ? 0 : 1;
}
