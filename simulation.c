/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 19:45:47 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/09 20:24:01 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	sim_start(t_sim *sim)
{
	init_sim_times(sim);
	if (sim->n_coders == 1)
		safe_pthread_create(&sim->coders[0].thread_id,
			single_coder, &sim->coders[0]);
	safe_pthread_create(pthread_t *thread, void *(*loop)(void *), void *coder);
}
