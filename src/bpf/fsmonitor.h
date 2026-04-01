#pragma once

#include <cstdint>

enum FsEventType : uint32_t {
    FS_EVENT_CREATE = 1,
    FS_EVENT_DELETE = 2,
    FS_EVENT_RENAME = 3,
    FS_EVENT_MODIFY = 4,
    FS_EVENT_ATTRIB = 5,
};

struct FsEvent {
    uint32_t type;
    uint32_t parent_ino;
    uint64_t ino;
    uint32_t parent_dev;
    char name[256];
    char new_name[256];
};
