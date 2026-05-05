enum Preset
{
	PRESET_0,
	PRESET_1,
	PRESET_2,
	PRESET_3,
	PRESET_4,
	PRESET_5,
};
const Preset target_presets[6] = {PRESET_0, PRESET_1, PRESET_2, PRESET_3, PRESET_4, PRESET_5};
struct PresetData
{
	uint16_t vol1 = 0;
	uint16_t vol2 = 0;
	uint16_t tone = 0;
};
static PresetData preset_data[6] = {
	{.vol1 = 0, .vol2 = 0, .tone = 0}, // Can only be set to 0.
	{.vol1 = 0, .vol2 = 0, .tone = 0}, // 0 to 65535
	{.vol1 = 0, .vol2 = 0, .tone = 0},
	{.vol1 = 0, .vol2 = 0, .tone = 0},
	{.vol1 = 0, .vol2 = 0, .tone = 0},
	{.vol1 = 0, .vol2 = 0, .tone = 0},
};
struct PotMotor
{
	uint16_t vol1 = 0;
	uint16_t vol2 = 0;
	uint16_t tone = 0;
};
static struct PotMotor pot_motor_target = {.vol1 = 0, .vol2 = 0, .tone = 0};

enum Mode
{
	INITIALISING,
	STABLE,
	TRANSIT,
	EDITING,
};
enum ButtonAction
{
	GO,
	EDIT,
	LOCK,
};
const ButtonAction pin_action[8] = {GO, GO, GO, GO, GO, GO, EDIT, LOCK};

struct DebounceOutput
{
	uint16_t changed_pins = 0x0000;
	uint16_t pin_values = 0x0000;
	uint8_t total_changes = 0;
};

static Mode current_mode = STABLE;
static Preset current_preset = PRESET_0;
static Preset target_preset = PRESET_0;
static bool locked = false;

void setup ()
{
	Serial.begin(9600);
	Serial.println("Red Box test");
};

void loop ()
{
	uint8_t changed_pin = 255;
	uint8_t changed_pin_value = 255;
	ButtonAction button_action;

	uint16_t current_register = readRegister16();
	DebounceOutput debounce_output = debounce(current_register);
	// ButtonAction button_action;

	if (debounce_output.total_changes == 1)
	{
		changed_pin = __builtin_ctz(debounce_output.changed_pins);
		button_action = pin_action[changed_pin];
	}

	switch (current_mode)
	{
	case INITIALISING:
		// TODO: load preset_data from FRAM via SPI.

		current_mode = STABLE;
		break;
	case STABLE:
		if (button_action == GO && !locked)
		{
			changed_pin_value = debounce_output.pin_values & (1 << changed_pin);
			// Wait until button has been pressed and released to allow user to pause.
			if (changed_pin_value == 0)
			{
				target_preset = target_presets[changed_pin];
				// TODO: send a message to turn off the current_preset light.
				// TODO: send a message to turn on the target_preset light.

				// TODO: send alphanumeric message: Going to preset `target_preset`!

				// TODO: get V1 V2 T stored in target_preset, and update.

				pot_motor_target.vol1 = preset_data[target_preset].vol1;
				pot_motor_target.vol2 = preset_data[target_preset].vol2;
				pot_motor_target.tone = preset_data[target_preset].tone;

				// TODO: send messages to Nano Everys.

				// TODO: finally send a MIDI message.
				current_mode = TRANSIT;
			}
		}
		else if (button_action == EDIT && !locked)
		{
			current_mode = EDITING;
		}
		else if (button_action == LOCK)
		{
			changed_pin_value = debounce_output.pin_values & (1 << changed_pin);
			if (changed_pin_value)
			{
				locked = !locked;
				// TODO: send a message to turn on or off the lock light.
			}
		}

		// TODO: enable rotation of pots.
		break;
	case TRANSIT:
		if (button_action == GO && !locked)
		{
			changed_pin_value = debounce_output.pin_values & (1 << changed_pin);
			// Wait until button has been pressed and released to allow user to pause.
			if (changed_pin_value == 0)
			{
				target_preset = target_presets[changed_pin];
				// TODO: send a message to turn off the current_preset light.
				// TODO: send a message to turn on the target_preset light.
			}
		}
		// TODO: for other button actions, signal Hold Your Horses!

		// TODO: Read motor pots.
		// TODO compare to
		// pot_motor_target.vol1
		// pot_motor_target.vol2
		// pot_motor_target.tone
		// and send motor control messages via I2C to Motor board.
		// TODO: perhaps do this all the time outside of transit mode.

		// TODO: detect if steppers have reached target positions AND if pots have reached target positions.
		// When they have then set current_preset to target_preset

		if (current_preset == target_preset)
		{
			current_mode = STABLE;
		}

		break;
	case EDITING:

		//
		// TODO: when finished, save preset_data to FRAM via SPI.
		break;
	}

	// TODO: detect pot movement when not in transit mode.
	// TODO: detect stress when in transit mode and move to EDITING mode or add a time target before actively transiting again?

	// TODO: perhaps replace this with pot_motor_target.vol1, pot_motor_target.vol2, and pot_motor_target.tone.
	if (current_preset != target_preset)
	{
		// current_preset = target_preset;
	}
};

DebounceOutput debounce (uint16_t current_register)
{
	DebounceOutput output = {};

	output.changed_pins = 0x0000;
	output.pin_values = 0x0000;
	output.total_changes = 0;

	return output;
};

uint16_t readRegister16 ()
{
	return 0x1010;
	// return Wire.read() | (Wire.read() << 8);
};
