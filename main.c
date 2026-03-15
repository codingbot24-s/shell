#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <bits/waitflags.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define LSH_RL_BUFSIZE 1024
#define LSH_TOK_BUFSIZE 64
#define LSH_TOK_DELIM " \t\r\n\a"

int lsh_cd(char **args);
int lsh_help(char **args);
int lsh_exit(char **args);

char *builtin_str[] = {
	"cd",
	"help",
	"exit"};

int (*builtin_func[])(char **) = {
	&lsh_cd,
	&lsh_help,
	lsh_exit,
};

int lsh_num_builtins()
{
	return sizeof(builtin_str) / sizeof(char *);
}

int lsh_cd(char **args)
{
	if (args[1] == NULL)
	{
		fprintf(stderr, "lsh: expected argument to \"cd\"\n");
	}
	else
	{
		if (chdir(args[1]) != 0)
		{
			perror("lsh");
		}
	}
	return 1;
}

int lsh_help(char **args)
{
	int i;
	printf("prime coder's LSH\n");
	printf("Type program names and arguments, and hit enter.\n");
	printf("The following are built in:\n");

	for (int i = 0; i < lsh_num_builtins(); i++)
	{
		printf("  %s\n", builtin_str[i]);
	}

	printf("Use the man command for information on other programs.\n");
	return 1;
}

int lsh_exit(char **args)
{
	return 0;
}

int lsh_launch(char **args)
{
	__pid_t pid, wpid;
	int status;
	pid = fork();
	if (pid == 0)
	{
		if (execvp(args[0], args) == -1)
		{
			perror("lsh");
		}
		exit(EXIT_FAILURE);
	}
	else if (pid < 0)
	{
		perror("lsh");
	}
	else
	{
		do
		{
			wpid = waitpid(pid, &status, WUNTRACED);
		} while (!WIFEXITED(status) && !WIFSIGNALED(status));
	}

	return 1;
}

int lsh_execute(char **args)
{
	if (args[0] == NULL)
	{
		return -1;
	}
	for (int i = 0; i < lsh_num_builtins(); i++)
	{
		if (strcmp(args[0], builtin_str[i]) == 0)
		{
			return (*builtin_func[i])(args);
		}
	}

	return lsh_launch(args);
}

char **lsh_split_line(char *line)
{
	int buf_size = LSH_TOK_BUFSIZE;
	int pos = 0;
	char **tokens = malloc(buf_size * sizeof(char *));
	char *token;
	if (!tokens)
	{
		fprintf(stderr, "failed allocating for tokens\n");
		exit(EXIT_FAILURE);
	}
	token = strtok(line, LSH_TOK_DELIM);
	while (token != NULL)
	{
		tokens[pos] = token;
		pos++;
		if (pos >= buf_size)
		{
			buf_size += LSH_RL_BUFSIZE;
			tokens = realloc(tokens, buf_size * sizeof(char *));
			if (!tokens)
			{
				fprintf(stderr, "failed reallocating for tokens\n");
				exit(EXIT_FAILURE);
			}
		}
		token = strtok(NULL, LSH_TOK_DELIM);
	}
	tokens[pos] = NULL;
	return tokens;
}

char *lsh_read_line()
{
	int buf_size = LSH_RL_BUFSIZE;
	int pos = 0;
	char *buf = malloc(sizeof(char) * buf_size);
	int c;

	if (!buf)
	{
		fprintf(stderr, "cant allocate a buff for read line\n");
		exit(EXIT_FAILURE);
	}
	while (1)
	{
		/*
			we can use get line also
		*/
		c = getchar();
		if (c == EOF || c == '\n')
		{
			buf[pos] = '\0';
			return buf;
		}
		else
		{
			buf[pos] = c;
		}
		pos++;

		if (buf_size >= pos)
		{
			buf_size += LSH_RL_BUFSIZE;
			buf = realloc(buf, buf_size);
			if (!buf)
			{
				fprintf(stderr, "cant realloc\n");
				exit(EXIT_FAILURE);
			}
		}
	}
}

void lsh_loop()
{
	char *line;
	char **args;
	int status;

	do
	{
		printf("> ");
		line = lsh_read_line();
		args = lsh_split_line(line);
		status = lsh_execute(args);

		free(line);
		free(args);
	} while (status);
}

int main(int argc, char **argv)
{
	lsh_loop();

	return EXIT_SUCCESS;
}
