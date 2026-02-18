/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Signal.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/18 20:49:02 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/18 20:59:23 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SIGNAL_HPP
# define SIGNAL_HPP

# include <csignal>
/*
TERM, INT	fast shutdown -> not like shell it still closes the sockets (its just fast not fastest XD)
QUIT	graceful shutdown
HUP	changing configuration, keeping up with a changed time zone 
(only for FreeBSD and Linux), starting new worker processes with a 
new configuration, graceful shutdown of old worker processes -> think about it its hard to make
-> when change port need to change new sockets port and not kill old ones instead 
work still until clients quit.
-> since we dont have any worker we could just pass this
USR1	re-opening log files
USR2	upgrading an executable file
WINCH	graceful shutdown of worker processes -> cant since we cant havnt any worker [fork]
*/
class Signal
{
private:
	static volatile sig_atomic_t	fast_shutdown; // term, int
	static volatile sig_atomic_t	graceful_shutdown; // quit
	static volatile sig_atomic_t	reopen_log_files; // usr1

	Signal(void);
	Signal(const Signal &);
	Signal	&operator=(const Signal &);
	~Signal(void);

	static void	handler(int sig);
public:
	static void init();

	// checkers-getters
	static bool	checkShutdown();
	static bool	checkGracefulShutdown();
	static bool	checkReopenLogFiles();
	// reset flag
	static void	resetReopenLogFiles();
};

#endif
