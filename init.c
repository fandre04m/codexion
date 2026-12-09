/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/09/23 20:19:43 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/09 19:25:50 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	init_dongles(t_sim *sim)
{
	int			i;
	t_dongle	*dongle;

	i = -1;
	while (++i < sim->n_coders)
	{
		dongle = sim->dongles + i;
		dongle->dongle_id = i + 1;
		dongle->in_use = false;
		dongle->ready_at = 0;
		if (safe_mutex_handle(&dongle->dongle_mtx, M_INIT))
			return (1);
		dongle->coder_count = 0;
		sim->dongle_init = i + 1;
	}
	return (0);
}

static void	init_coders(t_sim *sim)
{
	int		i;
	t_coder	*coder;

	i = -1;
	while (++i < sim->n_coders)
	{
		coder = sim->coders + i;
		coder->coder_id = i + 1;
		coder->last_comp_start = 0;
		coder->left_dongle = &sim->dongles[i];
		coder->right_dongle = &sim->dongles[(i + 1) % sim->n_coders];
		coder->n_compiles = 0;
		coder->finished = false;
		coder->req_state = NOT_SUBMITTED;
		coder->req_number = 0;
		coder->req_deadline = 0;
		coder->sim = sim;
	}
}

int	init_data(t_sim *sim)
{
	if (safe_mutex_handle(&sim->sim_mtx, M_INIT))
		return (1);
	sim->clean_stage = CLEAN_SIM_MTX;
	if (safe_cond_handle(&sim->state_changed, C_INIT))
		return (1);
	sim->clean_stage = CLEAN_COND;
	if (safe_mutex_handle(&sim->output_mtx, M_INIT))
		return (1);
	sim->clean_stage = CLEAN_OUTPUT;
	sim->end_sim = false;
	sim->stop_reason = STOP_NONE;
	sim->next_req_number = 1;
	sim->dongles = malloc(sizeof(t_dongle) * sim->n_coders);
	if (!sim->dongles)
		return (error_msg("Dongles malloc failed.", 1));
	sim->coders = malloc(sizeof(t_coder) * sim->n_coders);
	if (!sim->coders)
		return (error_msg("Coders malloc failed.", 1));
	if (init_dongles(sim))
		return (1);
	init_coders(sim);
	return (0);
}

void	init_sim_times(t_sim *sim)
{
	int			i;
	long long	sim_start_ms;

	i = -1;
	sim_start_ms = current_time_ms();
	sim->sim_start_time = sim_start_ms;
	while (++i < sim->n_coders)
		sim->coders[i].last_comp_start = sim_start_ms;
}
