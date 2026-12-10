/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   workers_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/10 18:52:18 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/10 19:01:02 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	check_completion(t_coder *coder)
{
	safe_mutex_handle(&coder->sim->sim_mtx, M_LOCK);
	if (coder->sim->end_sim)
	{
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (0);
	}
	coder->n_compiles++;
	if (coder->n_compiles == coder->sim->req_compiles)
	{
		coder->finished = true;
		coder->sim->finished_coders++;
		if (coder->sim->finished_coders == coder->sim->n_coders)
			record_stop(coder->sim, STOP_ALL_COMPLETE, true);
		safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
		return (0);
	}
	safe_mutex_handle(&coder->sim->sim_mtx, M_UNLOCK);
	return (1);
}
