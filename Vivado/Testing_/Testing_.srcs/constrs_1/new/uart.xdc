# UART - Pmod JC

# JC1 = TX
set_property PACKAGE_PIN V15 [get_ports uart_rtl_txd]
set_property IOSTANDARD LVCMOS33 [get_ports uart_rtl_txd]

# JC2 = RX
set_property PACKAGE_PIN W15 [get_ports uart_rtl_rxd]
set_property IOSTANDARD LVCMOS33 [get_ports uart_rtl_rxd]