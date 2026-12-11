/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/15 19:03:29 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 22:15:06 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int ac, char **av)
{
	t_sim		simulation;
	int			i;

	memset(&simulation, 0, sizeof(simulation));
	i = -1;
	if (ac == 9)
	{
		if (parse_input(&simulation, av))
			return (1);
		if (init_data(&simulation))
		{
			clean_sim(&simulation);
			return (1);
		}
		sim_start(&simulation);
		while (++i < simulation.n_coders)
		{
			printf("Number of compiles for coder %d: %d\n", i + 1, simulation.coders[i].n_compiles);
		}
		printf("Number of coders finished: %d\n", simulation.finished_coders);
		if (clean_sim(&simulation))
			return (1);
	}
	else
		return (error_msg("Wrong number of arguments.\n"
				G"Correct example: '5 800 100 100 100 5 50 fifo'"RST, 1));
	return (0);
}
