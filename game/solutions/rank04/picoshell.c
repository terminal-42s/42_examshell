//# headers | Headers
//! Headers for the allowed functions, listed alphabetically.
//? Header for standard I/O
#include <stdio.h>
//? Header for exit
#include <stdlib.h>
//? Header for the string functions
#include <string.h>
//? Header for wait
#include <sys/wait.h>
//? Header for pipe, fork, dup2, execvp and close
#include <unistd.h>

//# vars | picoshell() · variables
//! The loop needs the current pipe, the read end left over from the previous command, and an index.
//? Declare: a list of argv arrays, ended by NULL
int    picoshell(char **cmds[])
{
//? The child's id, from fork
	pid_t pid;
//? The pipe between this command and the next
	int fd[2];
//? Read end of the previous pipe: -1 means none yet || The first command keeps the normal stdin.
	int last_fd = -1;
//? Which command we are on
	int i = 0;

//# loop_start | picoshell() · pipe & fork
//! For each command: open a pipe only if another command follows, then fork. Any failure returns 1, closing the new pipe first.
//? For each command in the list
	while (cmds[i])
	{
//? Is there a next command, and does making its pipe fail? || The last command writes to the real stdout, so it gets no pipe.
		if (cmds[i + 1] && pipe(fd) == -1)
//? Error
			return (1);
//? Split into parent and child
		pid = fork();
//? Did fork fail?
		if (pid == -1)
		{
//? Was a pipe opened for this command?
			if (cmds[i + 1])
			{
//? Close its read end
				close(fd[0]);
//? Close its write end
				close(fd[1]);
			}
//? Error
			return (1);
		}

//# child | picoshell() · child
//! The child reads from the previous pipe, writes into the new one, closes every original end, and runs its command.
//? Are we the child?
		if (pid == 0)
		{
//? Is there a previous pipe to read from?
			if (last_fd != -1)
			{
//? Make it our stdin; did dup2 fail?
				if(dup2(last_fd, STDIN_FILENO) == -1)
//? End the child with an error
					exit(1);
//? Close the original: stdin holds the copy
				close(last_fd);
			}
//? Is there a next command to feed?
			if (cmds[i + 1])
			{
//? The read end is for the next command, not us: close it
				close(fd[0]);
//? Make the write end our stdout; did dup2 fail?
				if(dup2(fd[1], STDOUT_FILENO) == -1)
//? End the child with an error
					exit(1);
//? Close the original: stdout holds the copy
				close(fd[1]);
			}
//? Become the command || cmds[i][0] is the name, cmds[i] the whole argv.
			execvp(cmds[i][0], cmds[i]);
//? Only reached if execvp failed
			exit(1);
		}

//# parent | picoshell() · parent
//! The parent closes what it no longer needs and keeps the new read end for the next command.
//? Did we hold a read end from the previous pipe?
		if (last_fd != -1)
//? The child has its copy now: close ours
			close(last_fd);
//? Was a pipe made for this command?
		if(cmds[i + 1])
		{
//? Only the child writes into it: close our write end || Otherwise the next command never sees end of file.
			close(fd[1]);
//? Keep the read end for the next command
			last_fd = fd[0];
		}
//? Move to the next command
		i++;
	}

//# wait | picoshell() · wait
//! Wait for every child, then report success.
//? Wait for children until there are none left || wait returns -1 once no child is left.
	while (wait(NULL) > 0)
	{
//? Nothing to do per child
		;
	}
//? Success
	return (0);
}
