#pragma once

/// Stores compact packet flags in one 32-bit allocation unit for analyzer tests.
struct PacketControlFlags {
    unsigned int enabled : 1;
    unsigned int mode : 3;
    unsigned int retry_count : 4;
    unsigned int payload_class : 8;
};

static_assert(sizeof(PacketControlFlags) == sizeof(unsigned int));
