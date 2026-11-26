/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/15 19:03:29 by fandre-m          #+#    #+#             */
/*   Updated: 2026/11/26 18:34:38 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	test_priority(t_sim *sim)
{
	t_coder	coder1;
	t_coder	coder2;
	t_coder	coder3;
	bool	res;

	coder1 = sim->coders[0];
	coder2 = sim->coders[1];
	coder3 = sim->coders[2];
	coder1.req_number = 1;
	coder1.deadline = 40;
	coder2.req_number = 1;
	coder2.deadline = 40;
	coder3.req_number = 1;
	coder3.deadline = 40;
	res = has_priority(&coder1, &coder2);
	printf("%d\n", res);
	res = has_priority(&coder3, &coder2);
	printf("%d\n", res);
}

int	main(int ac, char **av)
{
	t_sim		simulation;

	memset(&simulation, 0, sizeof(simulation));
	if (ac == 9)
	{
		if (parse_input(&simulation, av))
			return (1);
		if (init_data(&simulation))
		{
			clean_sim(&simulation);
			return (1);
		}
		simulation.sim_start_time = current_time_ms();
		test_priority(&simulation);
		if (clean_sim(&simulation))
			return (1);
	}
	else
	{
		return (error_msg("Wrong number of arguments.\n"
				G"Correct example: '5 800 100 100 100 5 50 fifo'"RST, 1));
	}
	return (0);
}
