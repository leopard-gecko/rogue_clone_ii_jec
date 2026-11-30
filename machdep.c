/*
 * machdep.c
 *
 * This source herein may be modified and/or distributed by anybody who
 * so desires, with the following restrictions:
 *    1.)  No portion of this notice shall be removed.
 *    2.)  Credit shall not be taken for the creation of this source.
 *    3.)  This code is not to be traded, sold, or used for personal
 *         gain or profit.
 *
 */

/* POSIX system-dependent routines for macOS and Linux.
 * The historical internal curses.c is retained for reference only.
 * The supported build uses the system curses library.
 */
#ifdef UNIX

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <unistd.h>
#include <termios.h>
#include <pwd.h>
#include <errno.h>
#include "rogue.h"

/* Read a single byte without stdio buffering. The historical signal
 * callbacks may themselves prompt for a key: do not reenter getchar(). */
int
md_read_key(void)
{
    unsigned char ch;
    ssize_t n;

    do {
        n = read(STDIN_FILENO, &ch, 1);
    } while (n < 0 && errno == EINTR);
    return n == 1 ? (int) ch : EOF;
}

/* Discard unread input. md_read_key has no stdio type-ahead queue. */
void
md_slurp(void)
{
    (void) tcflush(STDIN_FILENO, TCIFLUSH);
}

/* curses owns the shell mode and restores it via endwin().  Change
 * only its active program mode, and save that mode for refresh()/resume.
 * Preserve ISIG, VINTR and VQUIT: Ctrl-C and Ctrl-backslash still have
 * their historical meaning. Ctrl-Z is handled by rgetchar(). */
void
md_control_keybord(boolean mode)
{
    struct termios tty;
    long disabled;

    if (mode || tcgetattr(STDIN_FILENO, &tty) != 0)
        return;
    tty.c_iflag &= ~(IXON | IXOFF);
    tty.c_lflag &= ~IEXTEN;
    disabled = fpathconf(STDIN_FILENO, _PC_VDISABLE);
    if (disabled >= 0) {
#ifdef VSUSP
        tty.c_cc[VSUSP] = (cc_t) disabled;
#endif
#ifdef VDSUSP
        tty.c_cc[VDSUSP] = (cc_t) disabled;
#endif
#ifdef VDISCARD
        tty.c_cc[VDISCARD] = (cc_t) disabled;
#endif
#ifdef VLNEXT
        tty.c_cc[VLNEXT] = (cc_t) disabled;
#endif
    }
    if (tcsetattr(STDIN_FILENO, TCSANOW, &tty) == 0)
        (void) def_prog_mode();
}

/* md_heed_signals():
 *
 * This routine tells the program to call particular routines when
 * certain interrupts/events occur:
 *
 *      SIGINT: call onintr() to interrupt fight with monster or long rest.
 *      SIGQUIT: call byebye() to check for game termination.
 *      SIGHUP: call error_save() to save game when terminal hangs up.
 *
 *		On VMS, SIGINT and SIGQUIT correspond to ^C and ^Y.
 *
 * This routine is not strictly necessary and can be stubbed.  This will
 * mean that the game cannot be interrupted properly with keyboard
 * input, this is not usually critical.
 */

static void
handle_interrupt(int signo)
{
	(void) signo;
	onintr();
}

static void
handle_quit(int signo)
{
	(void) signo;
	byebye();
}

static void
handle_hangup(int signo)
{
	(void) signo;
	error_save();
}

void
md_heed_signals(void)
{
	signal(SIGINT, handle_interrupt);
	signal(SIGQUIT, handle_quit);
	signal(SIGHUP, handle_hangup);
}

/* md_ignore_signals():
 *
 * This routine tells the program to completely ignore the events mentioned
 * in md_heed_signals() above.  The event handlers will later be turned on
 * by a future call to md_heed_signals(), so md_heed_signals() and
 * md_ignore_signals() need to work together.
 *
 * This function should be implemented or the user risks interrupting
 * critical sections of code, which could cause score file, or saved-game
 * file, corruption.
 */

void
md_ignore_signals(void)
{
	signal(SIGQUIT, SIG_IGN);
	signal(SIGINT, SIG_IGN);
	signal(SIGHUP, SIG_IGN);
}

/* md_get_file_id():
 *
 * This function returns an integer that uniquely identifies the specified
 * file.  It need not check for the file's existence.  In UNIX, the inode
 * number is used.
 *
 * This function need not be implemented.  To stub the routine, just make
 * it return 0.  This will make the game less able to prevent users from
 * modifying saved-game files.  This is probably no big deal.
 */

int
md_get_file_id(char *fname)
{
	struct stat sbuf;

	if (stat(fname, &sbuf)) {
		return(-1);
	}
	return((int) sbuf.st_ino);
}

/* md_link_count():
 *
 * This routine returns the number of hard links to the specified file.
 *
 * This function is not strictly necessary.  On systems without hard links
 * this routine can be stubbed by just returning 1.
 */

int
md_link_count(char *fname)
{
	struct stat sbuf;

	if (stat(fname, &sbuf) != 0)
		clean_up(JSTR("セーブファイルの情報を取得できません。", "cannot stat saved game"));
	return((int) sbuf.st_nlink);
}

/* md_gct(): (Get Current Time)
 *
 * This function returns the current year, month(1-12), day(1-31), hour(0-23),
 * minute(0-59), and second(0-59).  This is used for identifying the time
 * at which a game is saved.
 *
 * This function is not strictly necessary.  It can be stubbed by returing
 * zeros instead of the correct year, month, etc.  If your operating
 * system doesn't provide all of the time units requested here, then you
 * can provide only those that it does, and return zeros for the others.
 * If you cannot provide good time values, then users may be able to copy
 * saved-game files and play them.  
 */

void
md_gct(struct rogue_time *rt_buf)
{
	struct tm *t;
	time_t seconds;

	time(&seconds);
	t = localtime(&seconds);
	if (!t) {
		memset(rt_buf, 0, sizeof(*rt_buf));
		return;
	}

	rt_buf->year = t->tm_year;
	rt_buf->month = t->tm_mon + 1;
	rt_buf->day = t->tm_mday;
	rt_buf->hour = t->tm_hour;
	rt_buf->minute = t->tm_min;
	rt_buf->second = t->tm_sec;
}

/* md_gfmt: (Get File Modification Time)
 *
 * This routine returns a file's date of last modification in the same format
 * as md_gct() above.
 *
 * This function is not strictly necessary.  It is used to see if saved-game
 * files have been modified since they were saved.  If you have stubbed the
 * routine md_gct() above by returning constant values, then you may do
 * exactly the same here.
 * Or if md_gct() is implemented correctly, but your system does not provide
 * file modification dates, you may return some date far in the past so
 * that the program will never know that a saved-game file being modified.  
 * You may also do this if you wish to be able to restore games from
 * saved-games that have been modified.
 */

void
md_gfmt(char *fname, struct rogue_time *rt_buf)
{
	struct stat sbuf;
	time_t seconds;
	struct tm *t;

	if (stat(fname, &sbuf) != 0)
		clean_up(JSTR("セーブファイルの情報を取得できません。", "cannot stat saved game"));
	seconds = sbuf.st_mtime;
	t = localtime(&seconds);
	if (!t) {
		memset(rt_buf, 0, sizeof(*rt_buf));
		return;
	}

	rt_buf->year = t->tm_year;
	rt_buf->month = t->tm_mon + 1;
	rt_buf->day = t->tm_mday;
	rt_buf->hour = t->tm_hour;
	rt_buf->minute = t->tm_min;
	rt_buf->second = t->tm_sec;
}

/* md_df: (Delete File)
 *
 * This function deletes the specified file, and returns true (1) if the
 * operation was successful.  This is used to delete saved-game files
 * after restoring games from them.
 *
 * Again, this function is not strictly necessary, and can be stubbed
 * by simply returning 1.  In this case, saved-game files will not be
 * deleted and can be replayed.
 */

boolean
md_df(char *fname)
{
	if (unlink(fname)) {
		return(0);
	}
	return(1);
}

/* md_gln: (Get login name)
 *
 * This routine returns the login name of the user.  This string is
 * used mainly for identifying users in score files.
 *
 * A dummy string may be returned if you are unable to implement this
 * function, but then the score file would only have one name in it.
 */

char *
md_gln(void)
{
	char *t;

	t = getlogin();
	if (!t || !*t) {
		struct passwd *pw = getpwuid(getuid());
		t = pw ? pw->pw_name : NULL;
	}
	return(t);
}

/* md_sleep:
 *
 * This routine causes the game to pause for the specified number of
 * seconds.
 *
 * This routine is not necessary at all, and can be stubbed with no ill
 * effects.
 */

void
md_sleep(int nsecs)
{
	(void) sleep(nsecs);
}

/* md_delay_ms:
 *
 * Pause for a small number of milliseconds.  This is used by the macOS
 * port to make running, thrown objects, and breath animation visible on
 * modern terminals.
 */

void
md_delay_ms(int msecs)
{
	if (msecs > 0) {
		struct timespec delay = { msecs / 1000, (msecs % 1000) * 1000000L };
		(void) nanosleep(&delay, NULL);
	}
}

/* md_getenv()
 *
 * This routine gets certain values from the user's environment.  These
 * values are strings, and each string is identified by a name.  The names
 * of the values needed, and their use, is as follows:
 *
 *   TERMCAP
 *     The name of the users's termcap file, NOT the termcap entries
 *     themselves.  This is used ONLY if the program is compiled with
 *     CURSES defined (-DCURSES).  Even in this case, the program need
 *     not find a string for TERMCAP.  If it does not, it will use the
 *     default termcap file as returned by md_gdtcf();
 *   TERM
 *     The name of the users's terminal.  This is used ONLY if the program
 *     is compiled with CURSES defined (-DCURSES).  In this case, the string
 *     value for TERM must be found, or the routines in curses.c cannot
 *     function, and the program will quit.
 *   ROGUEOPTS
 *     A string containing the various game options.  This need not be
 *     defined.
 *   HOME
 *     The user's home directory.  This is only used when the user specifies
 *     '~' as the first character of a saved-game file.  This string need
 *     not be defined.
 *
 * If your system does not provide a means of searching for these values,
 * you will have to do it yourself.  None of the values above really need
 * to be defined except TERM when the program is compiled with CURSES
 * defined.  In this case, as a bare minimum, you can check the 'name'
 * parameter, and if it is "TERM" find the terminal name and return that,
 * else return zero.  If the program is not compiled with CURSES, you can
 * get by with simply always returning zero.  Returning zero indicates
 * that their is no defined value for the given string.
 */

char *
md_getenv(char *name)
{
	char *value;

	value = getenv(name);

	return(value);
}

/* md_malloc()
 *
 * This routine allocates, and returns a pointer to, the specified number
 * of bytes.  This routines absolutely MUST be implemented for your
 * particular system or the program will not run at all.  Return zero
 * when no more memory can be allocated.
 */

char *
md_malloc(int n)
{
	char *t;

	t = malloc(n);
	return(t);
}

/* md_gseed() (Get Seed)
 *
 * This function returns a seed for the random number generator (RNG).  This
 * seed causes the RNG to begin generating numbers at some point in it's
 * sequence.  Without a random seed, the RNG will generate the same set
 * of numbers, and every game will start out exactly the same way.  A good
 * number to use is the process id, given by getpid() on most UNIX systems.
 *
 * You need to find some single random integer, such as:
 *   process id.
 *   current time (minutes + seconds) returned from md_gct(), if implemented.
 *   
 * It will not help to return "get_rand()" or "rand()" or the return value of
 * any pseudo-RNG.  If you don't have a random number, you can just return 1,
 * but this means your games will ALWAYS start the same way, and will play
 * exactly the same way given the same input.
 */

int
md_gseed(void)
{
	return(getpid());
}

/* md_exit():
 *
 * This function causes the program to discontinue execution and exit.
 * This function must be implemented or the program will continue to
 * hang when it should quit.
 */

_Noreturn void
md_exit(int status)
{
	exit(status);
}

/* Suspend from the existing Ctrl-Z command. Restore shell mode first,
 * temporarily use the default job-control signal action, then redraw
 * the preserved curses screen after the shell resumes us. */
void
tstp(void)
{
    struct sigaction old_action, action;

    memset(&action, 0, sizeof(action));
    action.sa_handler = SIG_DFL;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGTSTP, &action, &old_action) != 0)
        return;
    stop_window();
    (void) raise(SIGTSTP);
    (void) sigaction(SIGTSTP, &old_action, NULL);
    (void) reset_prog_mode();
    start_window();
    (void) touchwin(stdscr);
    (void) refresh();
    md_slurp();
}

#endif /* UNIX */
