//# headers | Headers
//! The headers for the allowed functions, plus sys/types.h for pid_t.
//? Header for exit
#include <stdlib.h>
//? Header for pid_t
#include <sys/types.h>
//? Header for pipe, fork, dup2, execvp and close
#include <unistd.h>

//# check_fork | ft_popen() · check, pipe & fork
//! Refuse bad arguments and make the pipe in one test, then fork. If fork fails, close both pipe ends so nothing leaks.
//? Declare: the program, its argv, and 'r' or 'w'
int ft_popen(const char *file, char *const argv[], char type)
{
//? Two ends: fd[0] is for reading, fd[1] is for writing
	int fd[2];
//? The child's id, from fork
	pid_t pid;

//? Bad file, bad argv, bad type, or the pipe fails? || || stops at the first true test, so pipe() only runs when the arguments are fine.
	if (!file || !argv || (type != 'r' && type != 'w') || pipe(fd) < 0)
//? Return -1
		return (-1);
//? Fork, keep the id, and check it failed, all in one line
	if ((pid = fork()) < 0)
	{
//? Close the read end || The pipe exists now: leaving it open is an fd leak.
		close(fd[0]);
//? Close the write end
		close(fd[1]);
//? Report the error
		return (-1);
	}

//# child | ft_popen() · child
//! One dup2 covers both cases: for 'r' the write end becomes stdout (1), for 'w' the read end becomes stdin (0). Then close both originals and become the command.
//? Are we the child?
	if (pid == 0)
	{
//? 'r': fd[1] onto stdout. 'w': fd[0] onto stdin || dup2(a, b) makes b point where a points.
		dup2(fd[type == 'r' ? 1 : 0], type == 'r' ? 1 : 0);
//? Close the original read end
		close(fd[0]);
//? Close the original write end || If a write end stays open, the reader never sees end of file.
		close(fd[1]);
//? Become the command
		execvp(file, argv);
//? Only reached if execvp failed
		exit(1);
	}

//# parent | ft_popen() · parent
//! The parent closes the end the child uses and returns the other one.
//? 'r': close the write end. 'w': close the read end
	close(fd[type == 'r' ? 1 : 0]);
//? 'r': return the read end. 'w': return the write end
	return (fd[type == 'r' ? 0 : 1]);
}
