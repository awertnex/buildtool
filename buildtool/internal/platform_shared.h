#ifndef BUILDTOOL_PLATFORM_SHARED_H
#define BUILDTOOL_PLATFORM_SHARED_H

/*  MIT License
 *
 *  Copyright (c) 2026 Lily Awertnex
 *
 *  Permission is hereby granted, free of charge, to any person obtaining a copy
 *  of this software and associated documentation files (the "Software"), to deal
 *  in the Software without restriction, including without limitation the rights
 *  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 *  copies of the Software, and to permit persons to whom the Software is
 *  furnished to do so, subject to the following conditions:
 *
 *  The above copyright notice and this permission notice shall be included in all
 *  copies or substantial portions of the Software.
 *
 *  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 *  SOFTWARE.
 */

#include "common.h"
#include "diagnostics.h"
#include "logger.h"
#include "memory.h"

/**
 *  @brief append @ref SLASH_NATIVE onto `path` if `path` not ending in @ref SLASH_NATIVE, null (`\n`) terminated.
 *
 *  @remark @ref build_err is set accordingly on failure.
 */
extern void check_slash(str *path);

/**
 *  @brief change all backslashes (`\`) to slashes ('\').
 *
 *  @remark @ref build_err is set accordingly on failure.
 */
extern void posix_slash(str *path);

/**
 *  @brief get `path` retracted to its parent directory.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 retract_path(str *path);

/**
 *  @brief get base name of `path`.
 *
 *  @param size max size of `dst` to use.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 get_base_name(const str *path, str *dst, u64 size);

/**
 *  @param log enable/disable logging.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 is_file_exists(const str *name, b8 log);

/**
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 is_dir(const str *name);

/**
 *  @param log enable/disable logging.
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 is_dir_exists(const str *name, b8 log);

/**
 *  @param dst pointer to `NULL` buffer to store file contents.
 *  @remark `dst` is allocated file size, + 1 if `terminate` is `TRUE`.
 *
 *  @param format read file `name` using `format` (@ref fopen() parameter).
 *  @param terminate enable/disable null (`\0`) termination.
 *
 *  @return file size in bytes.
 *  @return 0 on failure and @ref build_err is set accordingly.
 */
extern u64 get_file_contents(const str *name, void **dst, u64 size, b8 terminate);

/**
 *  @brief get directory entries at `name`.
 *
 *  @return `(bt_buf){0}` on failure and @ref build_err is set accordingly.
 */
extern bt_buf get_dir_contents(const str *name);

/**
 *  @brief get real path.
 *
 *  @internal
 *
 *  implemented in `platform_<PLATFORM>.h`.
 *
 *  @param path relative path.
 *  @param path_real result/canonical `path`, ending with slash (`/`).
 *
 *  @return non-zero on failure and @ref build_err is set accordingly.
 */
extern u32 get_path_absolute_internal(const str *path, str *path_real);

void check_slash(str *path)
{
    u64 len = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return;
    }

    len = strlen(path);
    if (len >= PATH_CAP - 1)
    {
        build_err = ERR_PATH_TOO_LONG;
        return;
    }

    if (path[len - 1] == '/' || path[len - 1] == '\\')
    {
        build_err = ERR_SUCCESS;
        return;
    }

    path[len] = SLASH_NATIVE;
    path[len + 1] = 0;
    build_err = ERR_SUCCESS;
}

void posix_slash(str *path)
{
    u64 len = 0, i = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return;
    }

    len = strlen(path);

    for (i = 0; i < len; ++i)
    {
        if (path[i] == '\\')
            path[i] = '/';
    }

    build_err = ERR_SUCCESS;
}

u32 retract_path(str *path)
{
    u64 len = 0, i = 0, stage = 0;

    if (!path)
    {
        build_err = ERR_POINTER_NULL;
        return build_err;
    }

    len = strlen(path);
    if (len <= 1)
    {
        LOGERROR(ERR_SIZE_TOO_SMALL, TRUE,
                "Failed to Retract Path, Size Too Small\n");
        return build_err;
    }

    for (i = 0; i < len; ++i)
    {
        if (stage == 1 &&
                (path[len - i - 1] == SLASH_NATIVE ||
                 path[len - i - 1] == SLASH_NON_NATIVE))
            break;
        if (path[len - i - 1])
        {
            path[len - i - 1] = 0;
            stage = 1;
        }
    }

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 get_base_name(const str *path, str *dst, u64 size)
{
    i64 i = 0;
    u64 len = 0;
    str path_resolved[PATH_CAP] = {0};

    if (size == 0)
    {
        LOGERROR(ERR_SIZE_TOO_SMALL, TRUE,
                logger_stringf("Failed to Get Base Name of '%s', 'size' Too Small\n", path));
        return build_err;
    }

    if (!path || !path[0] || !dst)
    {
        LOGERROR(ERR_POINTER_NULL, TRUE,
                "Failed to Get Base Name, Pointer NULL\n");
        return build_err;
    }

    len = strlen(path);
    if (len >= PATH_CAP - 1)
    {
        LOGERROR(ERR_PATH_TOO_LONG, TRUE,
                logger_stringf("Failed to Get Base Name of '%s', Path Too Long\n", path));
        return build_err;
    }

    snprintf(path_resolved, PATH_CAP, "%s", path);
    posix_slash(path_resolved);

    i = (i64)len - 1;
    if (path_resolved[i] == '/')
    {
        if (i == 0)
        {
            dst[0] = '/';
            build_err = ERR_SUCCESS;
            return build_err;
        }
        else --i;
    }

    while (i > 0 && path_resolved[i - 1] != '/')
        --i;

    snprintf(dst, size, "%s", path_resolved + i);

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 is_file_exists(const str *name, b8 log)
{
    struct stat stats = {0};
    if (bt_stat(name, &stats) == 0)
    {
#ifdef PLATFORM_LINUX
        if (S_ISREG(stats.st_mode) || S_ISLNK(stats.st_mode))
#else /* PLATFORM_WIN*/
        if (S_ISREG(stats.st_mode))
#endif /* PLATFORM_LINUX */
            build_err = ERR_SUCCESS;
        else
        {
            if (log)
                LOGERROR(ERR_IS_NOT_FILE, TRUE,
                        logger_stringf("'%s' is Not a File\n", name));
            else
                build_err = ERR_IS_NOT_FILE;
        }
    }
    else
    {
        if (log)
            LOGERROR(ERR_FILE_NOT_FOUND, TRUE,
                    logger_stringf("File '%s' Not Found\n", name));
        else
            build_err = ERR_FILE_NOT_FOUND;
    }

    return build_err;
}

u32 is_dir(const str *name)
{
    struct stat stats = {0};

    if (is_dir_exists(name, FALSE) != ERR_SUCCESS)
        return build_err;

    if (bt_stat(name, &stats) == 0)
    {
        if (S_ISDIR(stats.st_mode))
            build_err = ERR_SUCCESS;
        else
            build_err = ERR_IS_NOT_DIR;
    }
    else
        build_err = ERR_DIR_NOT_FOUND;

    return build_err;
}

u32 is_dir_exists(const str *name, b8 log)
{
    struct stat stats = {0};
    if (bt_stat(name, &stats) == 0)
    {
        if (S_ISDIR(stats.st_mode))
            build_err = ERR_SUCCESS;
        else
        {
            if (log)
                LOGERROR(ERR_IS_NOT_DIR, TRUE,
                        logger_stringf("'%s' is Not a Directory\n", name));
            else
                build_err = ERR_IS_NOT_DIR;
        }
    }
    else
    {
        if (log)
            LOGERROR(ERR_DIR_NOT_FOUND, TRUE,
                    logger_stringf("Directory '%s' Not Found\n", name));
        else build_err = ERR_DIR_NOT_FOUND;
    }

    return build_err;
}

u64 get_file_contents(const str *name, void **dst, u64 size, b8 terminate)
{
    FILE *file = NULL;
    u64 cursor = 0, len = 0;

    if (is_file_exists(name, TRUE) != ERR_SUCCESS)
            return 0;

    if ((file = fopen(name, "rb")) == NULL)
    {
        LOGERROR(ERR_FILE_OPEN_FAIL, TRUE,
                logger_stringf("Failed to Open File '%s'\n", name));
        return 0;
    }

    fseek(file, 0, SEEK_END);
    len = ftell(file);
    fseek(file, 0, SEEK_SET);

    if (mem_alloc(dst, len + (terminate ? 1 : 0),
                "get_file_contents().dst") != ERR_SUCCESS)
        goto cleanup;

    cursor = fread(*dst, size, len, file);

    fclose(file);
    if (terminate) ((u8*)(*dst))[len] = 0;
    build_err = ERR_SUCCESS;
    return cursor;

cleanup:

    if (file) fclose(file);
    return 0;
}

bt_buf get_dir_contents(const str *name)
{
    bt_buf nobuf = {0};
    str dir_name_absolute[PATH_CAP] = {0};
    str dir_name_absolute_usable[PATH_CAP] = {0};
    str entry_name_full[PATH_CAP] = {0};
    DIR *dir = NULL;
    struct dirent *entry = {0};
    bt_buf contents = {0};
    u64 i = 0;

    if (!name)
    {
        build_err = ERR_POINTER_NULL;
        return nobuf;
    }

    if (is_dir_exists(name, TRUE) != ERR_SUCCESS)
        return nobuf;

    if (get_path_absolute_internal(name, dir_name_absolute) != ERR_SUCCESS)
        goto cleanup;
    check_slash(dir_name_absolute);

    snprintf(dir_name_absolute_usable, PATH_CAP, "%s", dir_name_absolute);

    dir = opendir(dir_name_absolute);
    if (!dir)
    {
        build_err = ERR_DIR_OPEN_FAIL;
        goto cleanup;
    }

    while ((entry = readdir(dir)) != NULL)
        ++contents.memb;

    /* subtract for '.' and '..' */
    contents.memb -= 2;

    if (!contents.memb)
    {
        closedir(dir);
        mem_free_buf((void*)&contents, "get_dir_contents().dir_contents");

        build_err = ERR_DIR_EMPTY;
        return nobuf;
    }

    if (mem_alloc_buf(&contents, contents.memb,
                ID_CAP, "get_dir_contents().dir_contents") != ERR_SUCCESS)
        goto cleanup;

    rewinddir(dir);
    i = 0;
    while ((entry = readdir(dir)) != NULL)
    {
        if (!strncmp(entry->d_name, ".\0", 2) ||
                !strncmp(entry->d_name, "..\0", 3))
            continue;

        contents.i[i] = (u8*)contents.buf + i * ID_CAP;
        memcpy(contents.i[i], entry->d_name, ID_CAP - 1);
        snprintf(entry_name_full, PATH_CAP, "%s%s", dir_name_absolute_usable, entry->d_name);

        if (is_dir(entry_name_full) == ERR_SUCCESS)
            check_slash(contents.i[i]);
        ++i;
    }

    closedir(dir);

    build_err = ERR_SUCCESS;
    return contents;

cleanup:

    if (dir)
        closedir(dir);

    mem_free_buf((void*)&contents, "get_dir_contents().dir_contents");
    return nobuf;
}

#endif /* BUILDTOOL_PLATFORM_SHARED_H */
