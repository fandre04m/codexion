/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 19:45:47 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 12:49:28 by fandre-m         ###   ########.fr       */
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

void	sim_start(t_sim *sim)
{
	init_sim_times(sim);
	if (sim->n_coders == 1)
	{
		sim_one_coder(&sim->coders[0]);
		return ;
	}
}
