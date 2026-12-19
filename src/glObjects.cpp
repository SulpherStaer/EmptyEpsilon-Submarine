#include "glObjects.h"

#include <graphics/opengl.h>
#include <type_traits>
#include <cassert>

static_assert(std::is_same<uint32_t, GLuint>::value, "GLuint and uint32_t are *NOT* the same: troubles!");

#define GL_CHECK(statement) statement

namespace gl
{
    namespace details
    {
        void createBuffers(size_t count, uint32_t* buffers)
        {
            GL_CHECK(glGenBuffers(count, buffers));
        }
        void deleteBuffers(size_t count, const uint32_t* buffers)
        {
            GL_CHECK(glDeleteBuffers(count, buffers));
        }

    }

    ScopedBufferBinding::ScopedBufferBinding(uint32_t target, uint32_t buffer)
        :target{target}, buffer{buffer}
    {
        GL_CHECK(glBindBuffer(target, buffer));
    }

    ScopedBufferBinding::~ScopedBufferBinding()
    {
        GL_CHECK(glBindBuffer(target, GL_NONE));
    }

    ScopedVertexAttribArray::ScopedVertexAttribArray(int32_t attrib)
        :attrib{ attrib }
    {
        if (attrib != -1)
            GL_CHECK(glEnableVertexAttribArray(attrib));
    }

    ScopedVertexAttribArray::~ScopedVertexAttribArray()
    {
        if (attrib != -1)
            GL_CHECK(glDisableVertexAttribArray(attrib));
    }

    ScopedVertexAttribArray::ScopedVertexAttribArray(ScopedVertexAttribArray&& other) noexcept
        :attrib{other.attrib}
    {
        other.attrib = -1;
    }

    ScopedVertexAttribArray& ScopedVertexAttribArray::operator=(ScopedVertexAttribArray&& other) noexcept
    {
        if (this != &other)
        {
            if (attrib != -1 && attrib != other.attrib)
                GL_CHECK(glDisableVertexAttribArray(attrib));
            attrib = other.attrib;
            other.attrib = -1;
        }

        return *this;
    }

    bool isAvailable()
    {
        return true;
    }
} // namespace gl
