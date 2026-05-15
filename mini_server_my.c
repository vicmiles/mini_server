#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>

int     max_fd = 0;
int     next_id = 0;
int     ids[1024];
char    *msgs[1024];
fd_set  all_fds;
fd_set  read_fds;
fd_set  write_fds;
char    read_buf[1024];
char    write_buf[1024];

void fatal(void)
{
    write(2, "Fatal error\n", 12);
    exit(1);
}

void send_all(int except_fd, char *str)
{
    int fd = 0;

    while (fd <= max_fd)
    {
        if (fd != except_fd && FD_ISSET(fd, &write_fds))
            send(fd, str, strlen(str), 0);
        fd++;
    }
}

char *join(char *old, char *new)
{
    char    *res;
    int     len = 0;

    if (old)
        len = strlen(old);
    res = malloc(len + strlen(new) + 1);
    if (!res)
        return (NULL);
    res[0] = 0;
    if (old)
        strcat(res, old);
    strcat(res, new);
    free(old);
    return (res);
}

int get_line(char **buf, char **line)
{
    int     i = 0;
    char    *newbuf;

    *line = NULL;
    if (!*buf)
        return (0);
    while ((*buf)[i])
    {
        if ((*buf)[i] == '\n')
        {
            newbuf = calloc(strlen(*buf + i + 1) + 1, sizeof(char));
            if (!newbuf)
                return (-1);
            strcpy(newbuf, *buf + i + 1);
            *line = *buf;
            (*line)[i + 1] = 0;
            *buf = newbuf;
            return (1);
        }
        i++;
    }
    return (0);
}

void new_client(int server_fd)
{
    int                 client_fd;
    socklen_t           len;
    struct sockaddr_in  clientaddr;

    len = sizeof(clientaddr);
    client_fd = accept(server_fd, (struct sockaddr *)&clientaddr, &len);
    if (client_fd < 0)
        return;

    if (client_fd > max_fd)
        max_fd = client_fd;

    ids[client_fd] = next_id++;
    msgs[client_fd] = NULL;
    FD_SET(client_fd, &all_fds);

    sprintf(write_buf, "server: client %d just arrived\n", ids[client_fd]);
    send_all(client_fd, write_buf);
}

void remove_client(int fd)
{
    sprintf(write_buf, "server: client %d just left\n", ids[fd]);
    send_all(fd, write_buf);

    free(msgs[fd]);
    msgs[fd] = NULL;
    FD_CLR(fd, &all_fds);
    close(fd);
}

void client_message(int fd)
{
    int     bytes;
    char    *line;
    int     ret;
    char    *tmp;

    bytes = recv(fd, read_buf, 1000, 0);
    if (bytes <= 0)
    {
        remove_client(fd);
        return;
    }

    read_buf[bytes] = 0;
    tmp = join(msgs[fd], &read_buf);
    if (!tmp)
        fatal();
    msgs[fd] = tmp;

    while ((ret = get_line(&msgs[fd], &line)) > 0)
    {
        sprintf(write_buf, "client %d: ", ids[fd]);
        send_all(fd, write_buf);
        send_all(fd, line);
        free(line);
    }
    if (ret == -1)
        fatal();
}

int main(int argc, char **argv)
{
    int                 server_fd;
    int                 fd;
    struct sockaddr_in  servaddr;

    if (argc != 2)
    {
        write(2, "Wrong number of arguments\n", 26);
        exit(1);
    }

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
        fatal();

    FD_ZERO(&all_fds);
    FD_SET(server_fd, &all_fds);
    max_fd = server_fd;

    bzero(&servaddr, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(2130706433);
    servaddr.sin_port = htons(atoi(argv[1]));

    if (bind(server_fd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0)
        fatal();
    if (listen(server_fd, 10) < 0)
        fatal();

    while (1)
    {
        read_fds = all_fds;
        write_fds = all_fds;

        if (select(max_fd + 1, &read_fds, &write_fds, NULL, NULL) < 0)
            fatal();

        fd = 0;
        while (fd <= max_fd)
        {
            if (FD_ISSET(fd, &read_fds))
            {
                if (fd == server_fd)
                    new_client(server_fd);
                else
                    client_message(fd);
                break;
            }
            fd++;
        }
    }
    return (0);
}