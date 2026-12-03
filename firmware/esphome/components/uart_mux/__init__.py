"""uart_mux: share one physical half-duplex UART (e.g. RS485) between several
master-side protocol components. Each channel is a virtual UART; a channel that
writes takes the bus until its reply has finished (inter-frame gap) or the
response timeout expires. Writes from other channels wait, lowest channel index
first. Received bytes go only to the channel that owns the bus."""
import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import uart
from esphome.const import CONF_ID

CODEOWNERS = ["@wdawson"]
DEPENDENCIES = ["uart"]
MULTI_CONF = True

CONF_CHANNELS = "channels"
CONF_RESPONSE_TIMEOUT = "response_timeout"
CONF_FRAME_GAP = "frame_gap"

uart_mux_ns = cg.esphome_ns.namespace("uart_mux")
UartMux = uart_mux_ns.class_("UartMux", cg.Component, uart.UARTDevice)
UartMuxChannel = uart_mux_ns.class_("UartMuxChannel", uart.UARTComponent)

CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.GenerateID(): cv.declare_id(UartMux),
            cv.Required(CONF_CHANNELS): cv.All(
                cv.ensure_list(cv.Schema({cv.Required(CONF_ID): cv.declare_id(UartMuxChannel)})),
                cv.Length(min=1, max=8),
            ),
            cv.Optional(CONF_RESPONSE_TIMEOUT, default="600ms"): cv.positive_time_period_milliseconds,
            cv.Optional(CONF_FRAME_GAP, default="30ms"): cv.positive_time_period_milliseconds,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema("uart_mux", require_tx=True, require_rx=True)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await uart.register_uart_device(var, config)
    cg.add(var.set_response_timeout(config[CONF_RESPONSE_TIMEOUT]))
    cg.add(var.set_frame_gap(config[CONF_FRAME_GAP]))
    for ch in config[CONF_CHANNELS]:
        chan = cg.new_Pvariable(ch[CONF_ID])
        cg.add(var.add_channel(chan))
