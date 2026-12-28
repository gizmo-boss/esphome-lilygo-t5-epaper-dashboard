import esphome.codegen as cg
from esphome.components import display
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_LAMBDA, CONF_PAGES

CONF_ERASE_FRAMES = "erase_frames"
CONF_FULL_UPDATE_EVERY = "full_update_every"
CONF_MIN_INTERVAL = "min_interval"
CONF_SETTLE_TIME = "settle_time"


lilygo_t5_47_plus_ns = cg.esphome_ns.namespace("lilygo_t5_47_plus")
LilygoT547PlusDisplay = lilygo_t5_47_plus_ns.class_(
    "LilygoT547PlusDisplay", cg.PollingComponent, display.DisplayBuffer
)

CONFIG_SCHEMA = cv.All(
    display.FULL_DISPLAY_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(LilygoT547PlusDisplay),
            # Flash the panel clean this often to remove the traces quick refreshes leave.
            cv.Optional(CONF_FULL_UPDATE_EVERY, default="60min"): cv.positive_time_period_milliseconds,
            # Wait until rendering has been quiet for this long, to show related changes at once.
            cv.Optional(CONF_SETTLE_TIME, default="120ms"): cv.positive_time_period_milliseconds,
            # Changes nobody is waiting for are shown at most this often, see hurry().
            cv.Optional(CONF_MIN_INTERVAL, default="10s"): cv.positive_time_period_milliseconds,
            # Raise if old digits stay visible after a quick refresh.
            cv.Optional(CONF_ERASE_FRAMES, default=6): cv.int_range(min=1, max=30),
        }
    ).extend(cv.polling_component_schema("never")),
    cv.has_at_most_one_key(CONF_PAGES, CONF_LAMBDA),
    cv.only_with_arduino,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])

    await display.register_display(var, config)

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(display.DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))

    cg.add(var.set_full_update_every_ms(config[CONF_FULL_UPDATE_EVERY]))
    cg.add(var.set_settle_ms(config[CONF_SETTLE_TIME]))
    cg.add(var.set_min_interval_ms(config[CONF_MIN_INTERVAL]))
    cg.add(var.set_erase_frames(config[CONF_ERASE_FRAMES]))
