#include "phase_engine.h"
#include "pinmap.h"
#include "main.h"

#include "tim.h"   /* htim1, htim8 */

/* DMA handles live in tim.c; CubeMX doesn't put them in tim.h */
extern DMA_HandleTypeDef hdma_tim8_up, hdma_tim8_ch1, hdma_tim8_ch2,
                         hdma_tim8_ch3, hdma_tim8_ch4_trig_com, hdma_tim1_up;

/* Port order E, F, D, G, C, B - matches the PORT_x enum and the DMA streams */
static GPIO_TypeDef * const s_port[PE_NUM_PORTS] = { GPIOE, GPIOF, GPIOD, GPIOG, GPIOC, GPIOB };

/* One DMA stream per port, same E, F, D, G, C, B order */
static DMA_HandleTypeDef * const s_dma[PE_NUM_PORTS] = {
	&hdma_tim8_up, &hdma_tim8_ch1, &hdma_tim8_ch2,
	&hdma_tim8_ch3, &hdma_tim8_ch4_trig_com, &hdma_tim1_up
};

/* Which pins on each port are channels. Built from g_channels in pe_init(). */
static uint16_t s_mask[PE_NUM_PORTS];

/* What the DMA will play: 16 BSRR words per port */
static uint32_t s_pattern[PE_NUM_PORTS][PE_STEPS];

/* Phase of every channel: 0-15 = step where it goes high, PE_OFF = always low */
static uint8_t s_phase[PE_NUM_CHANNELS];

/* E and B are paced by update events, which write word 0 one step late.
   Store their step s at index s-1 so every port lines up. */
static const uint8_t s_shift[PE_NUM_PORTS] = { 1, 0, 0, 0, 0, 1 };

static void build_pattern(void)
{
	uint16_t high[PE_NUM_PORTS][PE_STEPS] = {0};   /* pins that are high at each step */

	for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
			uint8_t q = s_phase[ch];
			if (q == PE_OFF) continue;                  /* silent channel: never high */


	const channel_t *c = &g_channels[ch];
			for (int k = 0; k < PE_STEPS / 2; k++) {    /* high for 8 steps = 50% duty */
				high[c->port][(q + k) & (PE_STEPS - 1)] |= (uint16_t)(1u << c->bit);
			}
		}


	for (int p = 0; p < PE_NUM_PORTS; p++) {
		for (int s = 0; s < PE_STEPS; s++) {
			uint16_t set = high[p][s];
			uint16_t clr = s_mask[p] & (uint16_t)~set;   /* every other channel pin: low */
			s_pattern[p][(s - s_shift[p]) & (PE_STEPS - 1)] = ((uint32_t)clr << 16) | set;
		}
	}
}

void pe_init(void)
{
	/* 1. Work out which pins on each port are channels */
	for (int ch= 0; ch < PE_NUM_CHANNELS; ch++) {
		s_mask[g_channels[ch].port] |= (uint16_t)(1u << g_channels[ch].bit);
	}

	/* 2. Turn on the clock for every port we use */
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();
	__HAL_RCC_GPIOD_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	__HAL_RCC_GPIOF_CLK_ENABLE();
	__HAL_RCC_GPIOG_CLK_ENABLE();

	/* 3. Each port: outputs driven low, and an all-low pattern */
	for (int p = 0; p < PE_NUM_PORTS; p++) {
		s_port[p]->BSRR = (uint32_t)s_mask[p] << 16; /* latches low first */

		GPIO_InitTypeDef gi = {0};
		gi.Pin = s_mask[p];
		gi.Mode = GPIO_MODE_OUTPUT_PP;
		gi.Pull = GPIO_NOPULL;
		gi.Speed = GPIO_SPEED_FREQ_LOW;
		HAL_GPIO_Init(s_port[p], &gi);
		}

	/* 4. Every channel silent, and encode that into the pattern */
		for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
			s_phase[ch] = PE_OFF;
		}
		build_pattern();

}

/* Load a phase for every channel and rebuild the pattern.
   phase[ch] must be 0-15 or PE_OFF. Returns 0 on success, -1 if any value is bad
   (in that case nothing is changed). */
int pe_set_phases(const uint8_t phase[PE_NUM_CHANNELS])
{
	/* 1. Check everything first */
	for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
		if (phase[ch] >= PE_STEPS && phase[ch] != PE_OFF) {
			return -1;
		}
	}

	/* 2. All valid: copy and encode */
	for (int ch = 0; ch < PE_NUM_CHANNELS; ch++) {
		s_phase[ch] = phase[ch];
	}
	build_pattern();
	return 0;
}

/* Arm the six DMA streams and start the timers. Returns 0 on success, -1 on failure. */
int pe_start(void)
{
	/* 1. Each stream: pattern row -> that port's BSRR, 16 words, circular */
	for (int p = 0; p < PE_NUM_PORTS; p++) {
		if (HAL_DMA_Start(s_dma[p], (uint32_t)s_pattern[p],
		                  (uint32_t)&s_port[p]->BSRR, PE_STEPS) != HAL_OK) {
			return -1;   /* timers not started yet, so the pins stay low */
		}
	}

	/* 2. Let the timer events raise DMA requests */
	__HAL_TIM_ENABLE_DMA(&htim8, TIM_DMA_UPDATE | TIM_DMA_CC1 | TIM_DMA_CC2 |
	                             TIM_DMA_CC3 | TIM_DMA_CC4);
	__HAL_TIM_ENABLE_DMA(&htim1, TIM_DMA_UPDATE);

	/* 3. Start TIM1 only; its TRGO starts TIM8 in the same clock */
	HAL_TIM_Base_Start(&htim1);
	return 0;
}
