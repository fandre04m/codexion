/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   logger.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/17 15:02:10 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 16:14:13 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	log_state(t_coder *coder, char *msg, bool sim_mtx_held)
{
	long long	elapsed;

	if (!sim_mtx_held)
		safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	if (coder->sim->end_sim)
	{
		if (!sim_mtx_held)
			safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (1);
	}
	safe_mutex_handle(&coder->sim->output_mtx, M_LOCK);
	elapsed = current_time_ms() - coder->sim->sim_start_time;
	printf("%lld %d %s\n", elapsed, coder->coder_id, msg);
	safe_mutex_handle(&coder->sim->output_mtx, M_UNLOCK);
	if (!sim_mtx_held)
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (0);
}

void	log_burnout(t_coder *coder, char *msg)
{
	long long	elapsed;

	safe_mutex_handle(&coder->sim->output_mtx, M_LOCK);
	elapsed = current_time_ms() - coder->sim->sim_start_time;
	printf("%lld %d %s\n", elapsed, coder->coder_id, msg);
	safe_mutex_handle(&coder->sim->output_mtx, M_UNLOCK);
}
