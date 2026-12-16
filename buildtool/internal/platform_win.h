#ifndef BUILDTOOL_PLATFORM_WIN_H
#define BUILDTOOL_PLATFORM_WIN_H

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
#include "logger.h"
#include "memory.h"
#include "platform_shared.h"

#include <minwindef.h>
#include <wtypes.h>

#include <fileapi.h>
#include <handleapi.h>
#include <io.h>
#include <processthreadsapi.h>
#include <synchapi.h>
#include <winbase.h>
#include <winnt.h>

/* ---- section: implementation --------------------------------------------- */

u32 apply_file_stats_internal(const str *src, const str *dst)
{
    (void)src;
    (void)dst;
    return ERR_SUCCESS;
}

u32 copy_file_internal(const str *src, const str *dst)
{
    LPCSTR in_file = src;
    LPCSTR out_file = dst;
    DWORD err = 0;

    if (!CopyFileA(in_file, out_file, FALSE))
    {
        err = GetLastError();
        if (err == ERROR_FILE_NOT_FOUND)
        {
            LOGERROR(ERR_FILE_COPY_FAIL, FALSE,
                    logger_stringf("Failed to Copy File '%s' -> '%s', File Not Found\n", src, dst));
        }
        else
        {
            LOGERROR(ERR_FILE_COPY_FAIL, FALSE,
                    logger_stringf("Failed to Copy File '%s' -> '%s'\n", src, dst));
        }
        return build_err;
    }

    LOGTRACE(FALSE,
            logger_stringf("File Copied '%s' -> '%s'\n", src, dst));

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 copy_symlink_internal(const str *src, const str *dst)
{
    LOGWARNING(ERR_SYMLINK_COPY_FAIL,
            TRUE,
            "Failed to Copy Symlink, Symlink Not Supported on Platform: Windows\n");
    (void)src;
    (void)dst;
    return build_err;
}

u32 make_symlink(const str *from, const str *to, b8 overwrite)
{
    LOGWARNING(ERR_SYMLINK_CREATE_FAIL,
            TRUE,
            "Failed to Create Symlink, Symlink Not Supported on Platform: Windows\n");
    return build_err;
}

u32 get_path_absolute_internal(const str *path, str *path_real)
{
    if (!GetFullPathNameA(path, PATH_CAP, path_real, NULL))
    {
        build_err = ERR_GET_PATH_ABSOLUTE_FAIL;
        return build_err;
    }

    posix_slash(path_real);
    build_err = ERR_SUCCESS;
    return build_err;
}

u32 get_path_bin_root_internal(str *path)
{
    if (strlen(_pgmptr) + 1 >= PATH_CAP)
    {
        LOGFATAL(ERR_GET_PATH_BIN_ROOT_FAIL, FALSE,
                "Failed 'get_path_bin_root()', Process Aborted\n");
        return build_err;
    }

    strncpy(path, _pgmptr, PATH_CAP);
    retract_path(path);
    posix_slash(path);

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 exec(bt_buf *cmd, str *cmd_name)
{
    int exit_code = !_spawnvp(_P_WAIT, (const str *)cmd->i[0], (const str *const *)cmd->i);

    if (exit_code == -1)
    {
        LOGFATAL(ERR_EXEC_FAIL, TRUE,
                logger_stringf("Failed '%s'\n", cmd_name));
        return build_err;
    }
    else if (exit_code == 0)
        LOGSUCCESS(FALSE,
                logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
    else
    {
        LOGINFO(TRUE,
                logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
        build_err = ERR_EXEC_PROCESS_NON_ZERO;
        return build_err;
    }

    build_err = ERR_SUCCESS;
    return build_err;
}

#endif /* BUILDTOOL_PLATFORM_WIN_H */
