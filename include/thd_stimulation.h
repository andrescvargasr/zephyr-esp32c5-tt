/**
 * @file thd_stimulation.h
 * @author Andres C. Vargas R. (camilo.vargas@technaid.com gh: @andrescvargasr)
 * @brief
 * @version 0.1
 * @date 2025-03-05
 *
 *
 * TODO:
 * []
 * FIXME:
 * []
 */
#ifndef THD_STIMULATION_H
#define THD_STIMULATION_H

#include "params.h"

// Read NVS
extern data_nvs_t parameters_nvs_rd;

/*******************************************************************************
 *  THREADS NAME                                                               *
 ******************************************************************************/
#ifdef THD_STIMULATION
// Thread
void thread_stimulation(void);
#endif // End THD_STIMULATION
// Thread

#endif // End THD_STIMULATION_H