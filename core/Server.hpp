/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 19:24:26 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/18 19:24:48 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVER_HPP
# define SERVER_HPP

class Server
{
private:
	/* data */
private:
	Server(const Server &other);
	Server	&operator=(const Server &other);
public:
	Server(void);
	~Server(void);
	
	int		init();
	void	up();
	void	down();
};

#endif
