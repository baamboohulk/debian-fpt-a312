# Interactive root login only.

case "$-" in
    *i*)
        if [ "$(id -u)" = 0 ] &&
           [ -t 0 ] &&
           [ -t 1 ] &&
           [ ! -e /var/lib/a312/first-login.done ] &&
           [ -x /usr/local/sbin/a312-config ]; then

            /usr/local/sbin/a312-config --first-login ||
                printf '%s\n' 'Setup incomplete. Run a312-config to resume.'
        fi
        ;;
esac
