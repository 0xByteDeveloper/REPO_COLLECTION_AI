#!/bin/sh
# git credential helper — token'ı .gh_token'dan okur, asla ekrana/argumana yazmaz.
TOKEN_FILE="/home/z/my-project/scripts/.gh_token"
if [ -r "$TOKEN_FILE" ]; then
    printf 'username=x-access-token\npassword=%s\n' "$(cat "$TOKEN_FILE")"
fi
exit 0
