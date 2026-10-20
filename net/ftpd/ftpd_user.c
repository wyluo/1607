#include "ftpd_user.h"
#include "ftpd_common.h"

struct FTP_DEFAULT_USER_DIR defaultFtpUserDir[FTP_MAX_USER] = {
    {"ftp", "ftp123", "/data"},
    {"anonymous", "anonymous@example.com", "/data"},
};


int CheckUserAuth(char *user, char *pass)
{
    if (user == NULL || pass == NULL) {
        ftp_print(FTPD_ERROR, "%s\r\n", __func__);
        return FTP_ERROR_PARAM;
    }

    ftp_print(FTPD_INFO, "FTPS_UserAuthen. (user=%s, pass=%s)", user, pass);
    for (size_t i = 0; i < FTP_MAX_USER; i++) {
        if (strcmp(user, defaultFtpUserDir[i].userName) == 0) {
            if (strcmp(pass, defaultFtpUserDir[i].userPass) == 0) {
                return FTP_SUCESS;
            } else {
                return FTP_FAILL;
            }
        }
    }
    return FTP_FAILL;
}

char *GetUserFtpDirectory(const char *userName)
{
    if (userName == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < FTP_MAX_USER; i++) {
        if (strcmp(userName, defaultFtpUserDir[i].userName) == 0) {
            return defaultFtpUserDir[i].rootDirectory;
        }
    }
    return NULL;
}