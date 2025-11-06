#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <netdb.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

#pragma clang diagnostic ignored "-Wdeprecated-declarations"

int extract_message(char **buf, char **msg)
{
	char	*newbuf;
	int	i;

	*msg = 0;
	if (*buf == 0)
		return (0);
	i = 0;
	while ((*buf)[i])
	{
		if ((*buf)[i] == '\n')
		{
			newbuf = calloc(1, sizeof(*newbuf) * (strlen(*buf + i + 1) + 1));
			if (newbuf == 0)
				return (-1);
			strcpy(newbuf, *buf + i + 1);
			*msg = *buf;
			(*msg)[i + 1] = 0;
			*buf = newbuf;
			return (1);
		}
		i++;
	}
	return (0);
}

char *str_join(char *buf, char *add)
{
	char	*newbuf;
	int		len;

	if (buf == 0)
		len = 0;
	else
		len = strlen(buf);
	newbuf = malloc(sizeof(*newbuf) * (len + strlen(add) + 1));
	if (newbuf == 0)
		return (0);
	newbuf[0] = 0;
	if (buf != 0)
		strcat(newbuf, buf);
	free(buf);
	strcat(newbuf, add);
	return (newbuf);
}

/*******************************/

int maxFd = 0, count = 0;
fd_set readFds, writeFds, masterFds;
int clientIds[65000];
char *clientMessages[65000];
char bufferRead[1000], bufferWrite[100];

void fatal_error()
{
	write(2, "Fatal error\n", 12);
	exit(1);
}

void notifyOtherClients(int authorFd, char* message)
{
	for (int fd = 0; fd <= maxFd; fd++)
	{
		if (FD_ISSET(fd, &writeFds) && fd != authorFd)
			send(fd, message, strlen(message), 0);
	}
}

void addClient(int clientFd)
{
	if (clientFd > maxFd)
		maxFd = clientFd;
	clientIds[clientFd] = count++;
	clientMessages[clientFd] = NULL;
	FD_SET(clientFd, &masterFds);
	sprintf(bufferWrite, "server: client %d just arrived\n", clientIds[clientFd]);
	notifyOtherClients(clientFd, bufferWrite);
}

void removeClient(int clientFd)
{
	sprintf(bufferWrite, "server: client %d just left\n", clientIds[clientFd]);
	notifyOtherClients(clientFd, bufferWrite);
	FD_CLR(clientFd, &masterFds);
	free(clientMessages[clientFd]);
	close(clientFd);
}

void broadcastMessages(int clientFd)
{
	char* message;

	while (extract_message(&clientMessages[clientFd], &message))
	{
		sprintf(bufferWrite, "client %d: ", clientIds[clientFd]);
		notifyOtherClients(clientFd, bufferWrite);
		notifyOtherClients(clientFd, message);
		free(message);
	}
}

int main(int argc, char** argv)
{
	if (argc != 2)
	{
		write(2, "Wrong number of arguments\n", 26);
		exit(1);
	}

	int serverFd = socket(AF_INET, SOCK_STREAM, 0);
	if (serverFd == -1)
		fatal_error();
	maxFd = serverFd;
	FD_ZERO(&masterFds);
	FD_SET(serverFd, &masterFds);

	struct sockaddr_in serverAddress;
	bzero(&serverAddress, sizeof(serverAddress));
	serverAddress.sin_family = AF_INET;
	serverAddress.sin_addr.s_addr = htonl(2130706433); //127.0.0.1
	serverAddress.sin_port = htons(atoi(argv[1]));

	if ((bind(serverFd, (const struct sockaddr *)&serverAddress, sizeof(serverAddress))) != 0)
		fatal_error();
	if (listen(serverFd, 10) != 0)
		fatal_error();

	while (1)
	{
		readFds = writeFds = masterFds;
		if (select(maxFd + 1, &readFds, &writeFds, NULL, NULL) == -1)
			fatal_error();

		for (int fd = 0; fd <= maxFd; fd++)
		{
			if (!FD_ISSET(fd, &readFds))
				continue;

			if (fd == serverFd)
			{
				int clientFd = accept(serverFd, NULL, NULL);
				if (clientFd > 0)
				{
					addClient(clientFd);
					break;
				}
			}
			else
			{
				int n = recv(fd, bufferRead, 999, 0);
				if (n <= 0)
				{
					removeClient(fd);
					break;
				}
				else
				{
					bufferRead[n] = 0;
					clientMessages[fd] = str_join(clientMessages[fd], bufferRead);
					broadcastMessages(fd);
				}
			}
		}
	}

	return 0;
}
