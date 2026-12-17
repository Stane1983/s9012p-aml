/*
 * wf_os_api_file.c
 *
 * used for .....
 *
 * Author: luozhi
 *
 * Copyright (c) 2020 SmartChip Integrated Circuits(SuZhou ZhongKe) Co.,Ltd
 *
 *
 * This program is free software; you can redistribute  it and/or modify it
 * under  the terms of  the GNU General  Public License as published by the
 * Free Software Foundation;  either version 2 of the  License, or (at your
 * option) any later version.
 *
 */
/* include */
#include <linux/firmware.h>
#include "wf_os_api.h"

/*
 * Files (firmware image, wifi.cfg) are loaded through the kernel firmware
 * loader instead of opening them with filp_open()/kernel_read(). Those are
 * not available to drivers on Android GKI kernels, where they are exported
 * in the VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver
 * namespace only.
 *
 * Paths are relative to the firmware search path (/lib/firmware). For
 * compatibility with the old absolute path module parameters, a leading
 * /lib/firmware/ or /usr/lib/firmware/ is stripped.
 */
struct wf_os_file
{
    const struct firmware *fw;
};

static const char *wf_os_api_file_fw_name(const char *path)
{
    static const char * const prefixes[] =
    {
        "/lib/firmware/",
        "/usr/lib/firmware/",
    };
    size_t len;
    int i;

    for (i = 0; i < ARRAY_SIZE(prefixes); i++)
    {
        len = strlen(prefixes[i]);
        if (!strncmp(path, prefixes[i], len))
        {
            return path + len;
        }
    }

    return path;
}

wf_file *wf_os_api_file_open (const char *path)
{
    wf_file *file;
    const char *name;
    int err;

    if (path == NULL || path[0] == '\0')
    {
        return NULL;
    }

    name = wf_os_api_file_fw_name(path);
    if (name[0] == '/')
    {
        pr_err("%s: %s is not in the firmware directory\n", __func__, path);
        return NULL;
    }

    file = kzalloc(sizeof(*file), GFP_KERNEL);
    if (file == NULL)
    {
        return NULL;
    }

#if LINUX_VERSION_CODE >= KERNEL_VERSION(3, 14, 0)
    err = request_firmware_direct(&file->fw, name, NULL);
#else
    err = request_firmware(&file->fw, name, NULL);
#endif
    if (err)
    {
        kfree(file);
        return NULL;
    }

    return file;
}

int wf_os_api_file_read (wf_file *file, loff_t offset,
                         unsigned char *data, unsigned int size)
{
    size_t len;

    if (file == NULL || offset < 0 || offset >= file->fw->size)
    {
        return 0;
    }

    len = min_t(size_t, size, file->fw->size - offset);
    memcpy(data, file->fw->data + offset, len);

    return len;
}

size_t wf_os_api_file_size (wf_file *file)
{
    return file ? file->fw->size : 0;
}

void wf_os_api_file_close (wf_file *file)
{
    if (file == NULL)
    {
        return;
    }

    release_firmware(file->fw);
    kfree(file);
}
