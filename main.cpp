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

/*	Top-level try-catch wrapper: https://github.com/sasvariagoston/SG2PS/blob/master/main.cpp
	its look dirty on first look but it is actually a good practice cuz we just want log exception and logging
	its mean we just need to use RAII and on cpp try-cach has zero overhead (if no exception)

	Sutter & Alexandrescu, C++ Coding Standards, Item 74:
	Code should not accept an error if it doesn't have the context to do something useful
	about that error. If a function isn't going to handle (or translate, or deliberately absorb)
	an error itself, it should allow or enable the error to propagate up to a caller who can
	handle it
*/ 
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