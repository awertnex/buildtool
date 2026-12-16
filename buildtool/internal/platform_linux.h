#ifndef BUILDTOOL_PLATFORM_LINUX_H
#define BUILDTOOL_PLATFORM_LINUX_H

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

#include <sys/wait.h>

/* ---- section: implementation --------------------------------------------- */

u32 apply_file_stats_internal(const str *src, const str *dst)
{
    struct stat stats = {0};
    struct timespec ts[2] = {0};

    if (bt_stat(src, &stats) == 0)
        bt_chmod(dst, stats.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));
    else
    {
        LOGWARNING(ERR_FILE_STAT_FAIL, FALSE,
                logger_stringf("Failed to Apply File Stats '%s' -> '%s', 'bt_stat()' Failed\n", src, dst));
        return build_err;
    }

    if (stats.st_atim.tv_nsec == 0)
        stats.st_atim.tv_nsec = 1;
    else if (stats.st_atim.tv_nsec >= 1000000000L)
        stats.st_atim.tv_nsec = 1000000000L - 1;

    if (stats.st_mtim.tv_nsec == 0)
        stats.st_mtim.tv_nsec = 1;
    else if (stats.st_mtim.tv_nsec >= 1000000000L)
        stats.st_mtim.tv_nsec = 1000000000L - 1;

    ts[0] = stats.st_atim;
    ts[1] = stats.st_mtim;
    utimensat(AT_FDCWD, path, ts, AT_SYMLINK_NOFOLLOW);
}

u32 copy_file_internal(const str *src, const str *dst)
{
    str *in_file = NULL;
    FILE *out_file = NULL;
    u64 len = 0;

    if ((out_file = fopen(dst, "wb")) == NULL)
    {
        LOGERROR(ERR_FILE_OPEN_FAIL, FALSE,
                logger_stringf("Failed to Copy File '%s' -> '%s'\n", src, dst));
        return build_err;
    }

    len = get_file_contents(src, (void*)&in_file, 1, FALSE);
    if (build_err != ERR_SUCCESS || !in_file)
    {
        fclose(out_file);
        return build_err;
    }

    fwrite(in_file, 1, len, out_file);

    LOGTRACE(FALSE,
            logger_stringf("File Copied '%s' -> '%s'\n", src, dst));

    fclose(out_file);
    mem_free((void*)&in_file, len, "copy_file().in_file");

    if (bt_stat(src, &stats) == 0)
        bt_chmod(dst, stats.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO));
    else
    {
        LOGWARNING(ERR_FILE_STAT_FAIL, FALSE,
                logger_stringf("Failed to Copy File Permissions '%s' -> '%s', 'bt_stat()' Failed\n", src, dst));
        return build_err;
    }

    if (apply_file_stats_internal(src, dst) != ERR_SUCCESS)
        return build_err;

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 copy_symlink_internal(const str *src, const str *dst)
{
    str str_lnk[PATH_CAP] = {0}; /* store symlink's link in this buffer */

    if (readlink(src, str_lnk, PATH_CAP - 1) < 1)
    {
        LOGERROR(ERR_FILE_OPEN_FAIL, FALSE,
                logger_stringf("Failed to Copy Symlink '%s' -> '%s'\n", src, dst));
        return build_err;
    }

    str_lnk[strnlen(str_lnk, PATH_CAP - 1)] = '\0';

    if (is_file_exists(dst, FALSE) == ERR_SUCCESS)
        remove(dst);

    symlink(str_lnk, dst);

    LOGTRACE(FALSE,
            logger_stringf("Symlink Copied '%s' -> '%s'\n", src, dst));

    if (apply_file_stats_internal(src, dst) != ERR_SUCCESS)
        return build_err;

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 make_symlink(const str *from, const str *to, b8 overwrite)
{
    if (overwrite && is_file_exists(to, FALSE) == ERR_SUCCESS)
        remove(to);

    if (symlink(from, to) == 0)
    {
        LOGTRACE(FALSE,
                logger_stringf("Symlink Created '%s' -> '%s'\n", from, to));
        build_err = ERR_SUCCESS;
        return build_err;
    }

    switch (errno)
    {
        case EEXIST:
            LOGERROR(ERR_SYMLINK_CREATE_FAIL, TRUE,
                    logger_stringf("Failed to Create Symlink '%s' -> '%s', Symlink Already Exists\n", from, to));
            break;

        default:
            LOGERROR(ERR_SYMLINK_CREATE_FAIL, TRUE,
                    logger_stringf("Failed to Create Symlink '%s' -> '%s'\n", from, to));
    }

    return build_err;
}

u32 get_path_absolute_internal(const str *path, str *path_real)
{
    if (!realpath(path, path_real))
    {
        build_err = ERR_GET_PATH_ABSOLUTE_FAIL;
        return build_err;
    }

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 get_path_bin_root_internal(str *path)
{
    if (readlink("/proc/self/exe", path, PATH_CAP) < 1)
    {
        LOGFATAL(ERR_GET_PATH_BIN_ROOT_FAIL, FALSE,
                "Failed 'get_path_bin_root()', Process Aborted\n");
        return build_err;
    }

    path[strnlen(path, PATH_CAP - 1)] = '\0';

    build_err = ERR_SUCCESS;
    return build_err;
}

u32 exec(bt_buf *cmd, str *cmd_name)
{
    pid_t pid = fork();
    int status, exit_code = 0, sig;

    if (pid < 0)
    {
        LOGERROR(ERR_PROCESS_FORK_FAIL, TRUE,
                logger_stringf("Failed to Fork '%s'\n", cmd_name));
        return build_err;
    }
    else if (pid == 0)
    {
        execvp((const str*)cmd->i[0], (str *const *)cmd->i);
        LOGERROR(ERR_EXEC_FAIL, TRUE,
                logger_stringf("Failed '%s'\n", cmd_name));
        return build_err;
    }

    if (waitpid(pid, &status, 0) == -1)
    {
        LOGERROR(ERR_WAITPID_FAIL, TRUE,
                logger_stringf("Failed to Waitpid '%s'\n", cmd_name));
        return build_err;
    }

    if (WIFEXITED(status))
    {
        exit_code = WEXITSTATUS(status);
        if (exit_code == 0)
        {
            LOGSUCCESS(FALSE,
                    logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
        }
        else
        {
            LOGINFO(TRUE,
                    logger_stringf("'%s' Exit Code: %d\n", cmd_name, exit_code));
            build_err = ERR_EXEC_PROCESS_NON_ZERO;
            return build_err;
        }
    }
    else if (WIFSIGNALED(status))
    {
        sig = WTERMSIG(status);
        LOGFATAL(ERR_EXEC_TERMINATE_BY_SIGNAL, TRUE,
                logger_stringf("'%s' Terminated by Signal: %d, Process Aborted\n", cmd_name, sig));
        return build_err;
    }
    else
    {
        LOGERROR(ERR_EXEC_ABNORMAL_EXIT, TRUE,
                logger_stringf("'%s' Exited Abnormally\n", cmd_name));
        return build_err;
    }

    build_err = ERR_SUCCESS;
    return build_err;
}

#endif /* BUILDTOOL_PLATFORM_LINUX_H */
