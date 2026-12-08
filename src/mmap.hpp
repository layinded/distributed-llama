
#ifndef MMAP_HPP
#define MMAP_HPP

#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstddef>
#include <stdexcept>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/mman.h>
#include <fcntl.h>
#include <unistd.h>
#endif

struct MmapFile {
    void* data = nullptr;
    size_t size = 0;

#ifdef _WIN32
    HANDLE hFile = INVALID_HANDLE_VALUE;
    HANDLE hMapping = NULL;
#else
    int fd = -1;
#endif
};

inline int64_t seekToEnd(FILE* file) {
#ifdef _WIN32
    if (_fseeki64(file, 0, SEEK_END) != 0)
        throw std::runtime_error("Cannot seek to end of file");

    return _ftelli64(file);
#else
    if (fseeko(file, 0, SEEK_END) != 0)
        throw std::runtime_error("Cannot seek to end of file");

    return (int64_t)ftello(file);
#endif
}

inline void openMmapFile(MmapFile* file, const char* path, size_t size) {
    file->size = size;

#ifdef _WIN32
    file->hFile = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (file->hFile == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Cannot open model file");

    file->hMapping = CreateFileMappingA(
        file->hFile,
        NULL,
        PAGE_READONLY,
        0,
        0,
        NULL
    );

    if (file->hMapping == NULL) {
        CloseHandle(file->hFile);
        file->hFile = INVALID_HANDLE_VALUE;
        throw std::runtime_error("CreateFileMappingA failed");
    }

    file->data = MapViewOfFile(
        file->hMapping,
        FILE_MAP_READ,
        0,
        0,
        0
    );

    if (file->data == NULL) {
        CloseHandle(file->hMapping);
        CloseHandle(file->hFile);
        file->hMapping = NULL;
        file->hFile = INVALID_HANDLE_VALUE;
        throw std::runtime_error("MapViewOfFile failed");
    }

#else
    file->fd = open(path, O_RDONLY);

    if (file->fd == -1)
        throw std::runtime_error("Cannot open model file");

    file->data = mmap(
        NULL,
        size,
        PROT_READ,
        MAP_PRIVATE,
        file->fd,
        0
    );

    if (file->data == MAP_FAILED) {
        close(file->fd);
        file->fd = -1;
        throw std::runtime_error("Mmap failed");
    }
#endif
}

inline void closeMmapFile(MmapFile* file) {
#ifdef _WIN32
    if (file->data)
        UnmapViewOfFile(file->data);

    if (file->hMapping)
        CloseHandle(file->hMapping);

    if (file->hFile != INVALID_HANDLE_VALUE)
        CloseHandle(file->hFile);
#else
    if (file->data && file->data != MAP_FAILED)
        munmap(file->data, file->size);

    if (file->fd != -1)
        close(file->fd);
#endif
}

#endif
