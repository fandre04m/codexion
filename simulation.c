/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 19:45:47 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 13:25:14 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	sim_one_coder(t_coder *coder)
{
	safe_pthread_create(&coder->thread_id, single_coder, coder);
	safe_pthread_create(&coder->sim->monitor_t, monitor_loop, coder->sim);
	safe_pthread_join(&coder->thread_id);
	safe_pthread_join(&coder->sim->monitor_t);
}

static void	sim_multi_coders(t_sim *sim)
{
	int	i;

	i = -1;
	while (++i < sim->n_coders)
		safe_pthread_create(&sim->coders[i].thread_id,
			coder_loop, &sim->coders[i]);
	safe_pthread_create(&sim->monitor_t, monitor_loop, sim);
	i = -1;
	while (++i < sim->n_coders)
		safe_pthread_join(&sim->coders[i].thread_id);
	safe_pthread_join(&sim->monitor_t);
}

void	sim_start(t_sim *sim)
{
	init_sim_times(sim);
	if (sim->n_coders == 1)
		sim_one_coder(&sim->coders[0]);
	else
		sim_multi_coders(sim);
}
