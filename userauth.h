#ifndef USERAUTH_H
#define USERAUTH_H

// Terminal auth (existing)
int call_user_auth();

// GUI auth functions
int loginuser_gui(const char *username, const char *password);
int registeruser_gui(const char *username, const char *password);
void clearfile_gui(const char *filename);

#endif
