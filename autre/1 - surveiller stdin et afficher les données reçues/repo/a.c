/* surveiller stdin et afficher les données reçues */

#include <stdio.h>
#include <stdlib.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

int main()
{
	fd_set readFdsMaster, readFds;

	FD_ZERO(&readFdsMaster);
	FD_SET(0, &readFdsMaster);

	while (1)
	{
		readFds = readFdsMaster;

		if (select(1, &readFds, NULL, NULL, NULL) == -1)
		{
			perror("select");
			exit(EXIT_FAILURE);
		}

		if (FD_ISSET(0, &readFds))
		{
			char buffer[1024];
			ssize_t bytesRead = read(0, buffer, sizeof(buffer) - 1);
			if (bytesRead < 0)
			{
				perror("read");
				exit(EXIT_FAILURE);
			}
			else if (bytesRead == 0) // EOF
				break;
			else
			{
				buffer[bytesRead] = '\0';
				printf("Données reçues : %s", buffer);
			}
		}
	}

	return 0;
}
