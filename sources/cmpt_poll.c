#include <mint/cmpt.h>
#include <string.h>

long __CDECL cmpt_fpoll(POLLFD *fds, uint32_t nfds, int32_t timeout_ms)
{
    return Fpoll_time64(fds, nfds, timeout_ms < 0 ? -1 : timeout_ms);
}

long __CDECL cmpt_fselect(uint16_t timeout, void *read_mask, void *write_mask, void *except_mask)
{
    static const uint16_t event[3] = { POLLIN, POLLOUT, POLLPRI };
    void *output[3] = { read_mask, write_mask, except_mask };
    uint32_t masks[3] = {0}, requested, i, j, nfds = 0;
    POLLFD fds[32];
    long result;

    /* Copy all inputs before any output, including aliased bitmaps. */
    for (i = 0; i < 3; i++)
        if (output[i])
            memcpy(&masks[i], output[i], sizeof(masks[i]));

    requested = masks[0] | masks[1] | masks[2];
    for (i = 0; i < 32; i++) {
        uint32_t bit = UINT32_C(1) << i;

        if (!(requested & bit))
            continue;
        fds[nfds].fd = i;
        fds[nfds].events = 0;
        fds[nfds].revents = 0;
        for (j = 0; j < 3; j++)
            if (masks[j] & bit)
                fds[nfds].events |= event[j];
        nfds++;
    }

    result = Fpoll_time64(fds, nfds, timeout ? (int64_t)timeout : -1);
    if (result < 0)
        return result;

    result = 0;
    masks[0] = masks[1] = masks[2] = 0;
    for (i = 0; i < nfds; i++) {
        if (fds[i].revents & POLLNVAL) {
            masks[0] = masks[1] = masks[2] = 0;
            result = -37; /* GEMDOS EIHNDL */
            break;
        }
        for (j = 0; j < 3; j++) {
            uint16_t ready = event[j] | POLLERR | POLLHUP;

            if ((fds[i].events & event[j]) && (fds[i].revents & ready)) {
                masks[j] |= UINT32_C(1) << fds[i].fd;
                result++;
            }
        }
    }
    /* Write each shared bitmap once, after counting readiness per mask. */
    for (i = 0; i < 3; i++) {
        if (!output[i])
            continue;
        for (j = i + 1; j < 3; j++) {
            if (output[j] == output[i]) {
                masks[i] |= masks[j];
                output[j] = NULL;
            }
        }
        memcpy(output[i], &masks[i], sizeof(masks[i]));
    }
    return result;
}
