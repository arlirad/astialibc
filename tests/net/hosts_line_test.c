#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>

#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int failures;

#define CHECK(condition)                                                           \
    do {                                                                           \
        if (!(condition)) {                                                        \
            fprintf(stderr, "hosts check failed: %s:%d: %s\n", __FILE__, __LINE__, \
                    #condition);                                                   \
            ++failures;                                                            \
        }                                                                          \
    } while (0)

static const char* hosts_path;

const char* __astia_hosts_database_path(void) {
    return hosts_path;
}

static int create_fixture(char* path, const char* contents) {
    size_t length = strlen(contents);
    int    fd;

    strcpy(path, "/tmp/astia-hosts-XXXXXX");

    fd = mkstemp(path);
    if (fd < 0)
        return -1;

    if (length != 0 && write(fd, contents, length) != (long) length) {
        close(fd);
        unlink(path);

        return -1;
    }

    if (close(fd) != 0) {
        unlink(path);

        return -1;
    }

    return 0;
}

static void test_default_localhost(void) {
    hosts_path = "/tmp/astia-hosts-does-not-exist";

    unlink(hosts_path);

    struct hostent* entry = gethostbyname("localhost");

    CHECK(entry != NULL);

    if (entry != NULL && entry->h_addr_list[0] != NULL) {
        struct in_addr address;

        memcpy(&address, entry->h_addr_list[0], sizeof address);

        CHECK(address.s_addr == inet_addr("127.0.0.1"));
    }

    struct addrinfo  hints;
    struct addrinfo* result = NULL;

    memset(&hints, 0, sizeof hints);

    hints.ai_family   = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;

    CHECK(getaddrinfo("localhost", "80", &hints, &result) == 0);
    CHECK(result != NULL);
    CHECK(result != NULL && result->ai_family == AF_INET6);

    if (result != NULL && result->ai_addr != NULL) {
        const struct sockaddr_in6* address = (const struct sockaddr_in6*) result->ai_addr;

        CHECK(IN6_IS_ADDR_LOOPBACK(&address->sin6_addr));
    }

    freeaddrinfo(result);

    struct sockaddr_in loopback;

    char host[NI_MAXHOST];

    memset(&loopback, 0, sizeof loopback);

    loopback.sin_family = AF_INET;
    loopback.sin_port   = htons(22);

    inet_pton(AF_INET, "127.0.0.1", &loopback.sin_addr);

    CHECK(getnameinfo((const struct sockaddr*) &loopback, sizeof loopback, host,
                      sizeof host, NULL, 0, 0) == 0);
    CHECK(strcmp(host, "localhost") == 0);

    CHECK(getnameinfo((const struct sockaddr*) &loopback, sizeof loopback, host,
                      sizeof host, NULL, 0, NI_NAMEREQD) == 0);
    CHECK(strcmp(host, "localhost") == 0);

    CHECK(getnameinfo((const struct sockaddr*) &loopback, sizeof loopback, host,
                      sizeof host, NULL, 0, NI_NUMERICHOST) == 0);
    CHECK(strcmp(host, "127.0.0.1") == 0);
}

static void test_hosts_reverse_lookup(void) {
    char path[64];

    CHECK(create_fixture(path, "192.0.2.10 canonical.example alias.example\n"
                               "2001:db8::10 v6.example\n") == 0);

    hosts_path = path;

    struct sockaddr_in address;

    char host[NI_MAXHOST];

    memset(&address, 0, sizeof address);

    address.sin_family = AF_INET;

    inet_pton(AF_INET, "192.0.2.10", &address.sin_addr);

    CHECK(getnameinfo((const struct sockaddr*) &address, sizeof address, host,
                      sizeof host, NULL, 0, 0) == 0);
    CHECK(strcmp(host, "canonical.example") == 0);

    CHECK(getnameinfo((const struct sockaddr*) &address, sizeof address, host,
                      sizeof host, NULL, 0, NI_NUMERICHOST) == 0);
    CHECK(strcmp(host, "192.0.2.10") == 0);

    struct sockaddr_in6 address_v6;

    memset(&address_v6, 0, sizeof address_v6);

    address_v6.sin6_family = AF_INET6;

    inet_pton(AF_INET6, "2001:db8::10", &address_v6.sin6_addr);

    CHECK(getnameinfo((const struct sockaddr*) &address_v6, sizeof address_v6, host,
                      sizeof host, NULL, 0, 0) == 0);
    CHECK(strcmp(host, "v6.example") == 0);

    struct sockaddr_in missing;

    memset(&missing, 0, sizeof missing);

    missing.sin_family = AF_INET;

    inet_pton(AF_INET, "192.0.2.11", &missing.sin_addr);

    CHECK(getnameinfo((const struct sockaddr*) &missing, sizeof missing, host,
                      sizeof host, NULL, 0, NI_NAMEREQD) == EAI_NONAME);

    CHECK(getnameinfo((const struct sockaddr*) &missing, sizeof missing, host,
                      sizeof host, NULL, 0, 0) == 0);
    CHECK(strcmp(host, "192.0.2.11") == 0);

    unlink(path);
}

static void test_long_line_resynchronises(void) {
    char   contents[1024];
    char   path[64];
    size_t used = 0;

    struct hostent* entry;

    memcpy(contents, "192.0.2.1 ", 10);

    used = 10;

    memset(contents + used, 'a', 500);

    used += 500;

    memcpy(contents + used,
           " 203.0.113.9 victim.example\n"
           "198.51.100.7 ok.example\n",
           sizeof " 203.0.113.9 victim.example\n"
                  "198.51.100.7 ok.example\n");

    used += sizeof " 203.0.113.9 victim.example\n"
                   "198.51.100.7 ok.example\n" -
            1;

    if (used >= sizeof contents) {
        CHECK(0);

        return;
    }

    if (create_fixture(path, contents) != 0) {
        CHECK(0);

        return;
    }

    hosts_path = path;

    CHECK(gethostbyname("victim.example") == NULL);

    entry = gethostbyname("ok.example");

    CHECK(entry != NULL);

    if (entry != NULL && entry->h_addr_list[0] != NULL) {
        struct in_addr address;

        memcpy(&address, entry->h_addr_list[0], sizeof address);

        CHECK(address.s_addr == inet_addr("198.51.100.7"));
    }

    unlink(path);
}

int main(void) {
    test_default_localhost();
    test_hosts_reverse_lookup();
    test_long_line_resynchronises();

    if ((unsigned int) failures != 0) {
        printf("hosts_line_test: %d failure(s)\n", failures);

        return 1;
    }

    return 0;
}
