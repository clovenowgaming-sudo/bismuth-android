#include "Buffer.hpp"

using namespace geode::prelude;

/*
    Note on mapping:

    Buffers are never mapped directly. `map()` hands out a CPU side shadow copy
    and `flush()` uploads it with glBufferSubData. This is the path the mod
    always used on Windows (mapping was disabled) and it is the only one that
    works on OpenGL ES, where glMapBuffer is not available.
*/

Buffer::~Buffer() {
    delete[] mappedData;
    glDeleteBuffers(1, &id);
}

void Buffer::read(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);

#ifdef GEODE_IS_ANDROID
    // glGetBufferSubData does not exist in OpenGL ES, map the range instead
    if (bismuth_glMapBufferRange && bismuth_glUnmapBufferCore) {
        void* src = bismuth_glMapBufferRange(GL_ARRAY_BUFFER, offset, size, GL_MAP_READ_BIT);
        if (src) {
            memcpy(data, src, size);
            bismuth_glUnmapBufferCore(GL_ARRAY_BUFFER);
        }
    }
#else
    glGetBufferSubData(GL_ARRAY_BUFFER, offset, size, data);
#endif

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void Buffer::write(void* data, usize size, usize offset) {
    assert(data != nullptr);
    assert((offset + size) <= this->size);

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, id);
    glBufferSubData(GL_ARRAY_BUFFER, offset, size, data);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);
}

void* Buffer::map(i32 type) {
    if (mappedData) return nullptr;

    mappedData = new u8[size]();
    return mappedData;
}

void Buffer::unmap() {
    if (!mappedData) return;

    delete[] mappedData;
    mappedData = nullptr;
}

void Buffer::flush(usize offset, usize size) {
    if (!mappedData) return;

    write(mappedData + offset, size, offset);
}

UPtr<Buffer> Buffer::create(const char* name, usize size, GLenum usage) {
    u32 buffer;
    glGenBuffers(1, &buffer);

    glObjectLabel(GL_BUFFER, buffer, strlen(name), name);

    i32 previouslyBoundBuffer;
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previouslyBoundBuffer);

    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, size, NULL, usage);

    glBindBuffer(GL_ARRAY_BUFFER, previouslyBoundBuffer);

    auto ret = std::make_unique<Buffer>();
    ret->name = name;
    ret->id = buffer;
    ret->size = size;

    return ret;
}
