/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fandre-m <fandre-m@student.42porto.com>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/03 14:17:01 by fandre-m          #+#    #+#             */
/*   Updated: 2026/12/03 15:35:00 by fandre-m         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	check_burnout(t_coder *coder)
{
	long long	current_ms;
	long long	deadline;

	if (coder->sim->end_sim || coder->finished)
		return (false);

	current_ms = current_time_ms();
	deadline = coder->last_comp_start + coder->sim->time_burnout;
	if (current_ms < deadline)
		return (false);
	if (!record_stop(coder->sim, STOP_BURNOUT, true))
		return (false);
	log_burnout(coder, "burned out");
	return (true);
}
