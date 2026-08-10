void Default_Handler(void);

void TIM2_IRQHandler(void)
{
    Default_Handler();
}

void ADC_IRQHandler(void)
{
    Default_Handler();
}
