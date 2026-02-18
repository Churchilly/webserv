/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yusudemi <yusudemi@student.42kocaeli.co    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/17 19:46:00 by yusudemi          #+#    #+#             */
/*   Updated: 2026/02/18 21:08:42 by yusudemi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <cstdlib>
#include <iostream>
#include "Server.hpp"
#include "Signal.hpp"

// 

int main(int argc, char **argv)
{
	if (argc > 2) // 1-> default config | 2-> argv[1]
		return (1);
	
	// config file things
	
	Server	serv;
	// join config and server
	
	//serv.init(config);
	
	// signal handling
	Signal::init();
	// run server
	//serv.up();
	// cleanup
}