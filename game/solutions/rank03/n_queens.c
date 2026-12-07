//# headers | Headers
//! Two headers: one for malloc, free and atoi, one for write.
//? Header for malloc, free and atoi
#include <stdlib.h>
//? Header for write
#include <unistd.h>

//# absol | absol()
//! Absolute value, so a diagonal can be checked in both directions with one comparison.
//? Declare: the number
int	absol(int n)
{
//? Is it negative?
	if (n < 0)
//? Flip the sign
		n *= -1;
//? Give back the positive number
	return (n);
}

//# put_nbr | put_nbr()
//! Print one row number with write. A row can be 10 or more, so a single char is not enough.
//? Declare: the number to print
void	put_nbr(int n)
{
//? Declare a one-character buffer
	char	c;

//? Is it two digits or more?
	if (n >= 10)
//? Print the leading digits first
		put_nbr(n / 10);
//? Take the last digit as a character
	c = n % 10 + '0';
//? Write it
	write(1, &c, 1);
}

//# is_safe | is_safe()
//! Can a queen go on (row, col)? Compare with every queen already placed in the rows before it.
//? Declare: the board, and the queen index and the position to test
int	is_safe(int *board, int row, int col)
{
//? Start at the first placed queen
	int	i = 0;

//? For every queen before ours || Only those have been placed so far.
	while (i < row)
	{
//? Is that queen at the same position?
		if (board[i] == col)
//? Then the square is attacked
			return (0);
//? Is that queen on a diagonal? || On a diagonal, the position distance equals the index distance. The absolute value covers both directions.
		if (absol(board[i] - col) == absol(i - row))
//? Then the square is attacked
			return (0);
//? Next placed queen
		i++;
	}
//? No queen attacks: the square is safe
	return (1);
}

//# n_queen | n_queen()
//! Place queens one by one. Try every position. When one is safe, put the queen there and go on to the next queen.
//? Declare: the board, the size, and the queen to place
void	n_queen(int *board, int n, int row)
{
//? Start trying at the first position
	int	i = 0;

//? Have all queens been placed?
	if (row == n)
	{
//? For every queen
		while (i < n)
		{
//? Print its position
			put_nbr(board[i]);
//? Is it not the last one?
			if (i != n - 1)
//? Then print a space || No space after the last number.
				write(1, " ", 1);
//? Next queen
			i++;
		}
//? End the line
		write(1, "\n", 1);
//? Go back and look for other boards
		return ;
	}
//? Try every position for this queen
	while (i < n)
	{
//? Can a queen stand here?
		if (is_safe(board, row, i))
		{
//? Put the queen here
			board[row] = i;
//? Place the next queen || When that call returns, the loop simply tries the next position. Overwriting board[row] is the undo.
			n_queen(board, n, row + 1);
		}
//? Next position
		i++;
	}
}

//# main | main()
//! Read the board size, allocate one slot per queen, start placing at queen 0.
//? Start main with the argument count and values
int	main(int argc, char **argv)
{
//? Declare the board size
	int	n;
//? Declare the board: one position per queen
	int	*board;

//? Not exactly one argument?
	if (argc != 2)
//? Exit with an error
		return (1);
//? Turn the argument into a number
	n = atoi(argv[1]);
//? Nothing to place?
	if (n <= 0)
//? Exit quietly
		return (0);
//? Allocate one int per queen
	board = malloc(n * sizeof(int));
//? Did the allocation fail?
	if (!board)
//? Exit with an error
		return (1);
//? Start placing from queen 0
	n_queen(board, n, 0);
//? Free the board
	free(board);
//? Done: success
	return (0);
}
