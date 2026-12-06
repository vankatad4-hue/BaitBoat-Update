
#include "joystick.h"
#include "centre_sampler.h"
#include "manual_speed_profile.h"

#include "boat_commands.h"
#include "boat_radio.h"
#include <Preferences.h>

// --------------------------------------------------
// ADC CONFIGURATION
// --------------------------------------------------

static const int ADC_MINIMUM = 0;
static const int ADC_MAXIMUM = 4095;

// Minimum useful span on either side of the centre.
static const int MINIMUM_AXIS_SPAN = 150;

// Motor commands are limited to approximately 20 Hz.
static const uint32_t COMMAND_INTERVAL_MS = 50;

// --------------------------------------------------
// MODULE SETTINGS
// --------------------------------------------------

static JoystickReadCallback readCallback = nullptr;

static ControlLayout selectedLayout = CONTROL_TANK;
static remote_manual_speed::Profile manualSpeed;

static AutopilotOverride selectedOverride =
    OVERRIDE_TEMPORARY;

// Default calibration for a 12-bit ADC.
// These values MUST be replaced by real calibration.
static JoystickCalibration calibration =
{
    {0, 2048, 4095},
    {0, 2048, 4095},
    {0, 2048, 4095},
    {0, 2048, 4095},
    65
};

// Latest joystick readings.
static JoystickSnapshot snapshot = {};

// Calibration state.
static bool calibrationMode = false;
static CentreCaptureState centreState = CENTRE_IDLE;
static uint8_t centreCount = 0;
static CentreSampler centreSampler;
// Stop center sampling with an explicit failure state; never leave a partial capture running.
static void failCentre() { if (centreState == CENTRE_RUNNING) centreState = CENTRE_FAILED; }
static bool endpointCapture = false;
static bool calibrationValid = false; // No motor output until a real calibration succeeds.

// Values collected during endpoint calibration.
static JoystickRaw capturedMinimum;
static JoystickRaw capturedMaximum;

// Command timing.
static uint32_t lastCommandTime = 0;

// Autopilot override state.
static bool manualArmed = false;
static bool manualModeRequested = false;
static bool overrideMoved=false;
static uint32_t lastResumeAttempt=0;
static bool uiNavigationActive = false;
static bool uiHandbackNeutralRequired = false;

// Persistent control settings and validated joystick calibration (ESP32 NVS).
static Preferences joystickPrefs;
// Validate one persisted axis against ADC bounds and minimum travel on both sides.
static bool axisSetValid(const AxisCalibration &a)
{
    return a.minimum >= ADC_MINIMUM && a.maximum <= ADC_MAXIMUM &&
           a.centre > a.minimum && a.centre < a.maximum &&
           a.centre-a.minimum >= MINIMUM_AXIS_SPAN &&
           a.maximum-a.centre >= MINIMUM_AXIS_SPAN;
}
// Accept calibration only when all four axes and the dead-zone value are valid.
static bool fullCalibrationValid(const JoystickCalibration &v)
{
    return axisSetValid(v.leftX)&&axisSetValid(v.leftY)&&axisSetValid(v.rightX)&&axisSetValid(v.rightY)&&v.deadZone>=10&&v.deadZone<=120;
}
// Persist calibration and layout with a validity marker written last so partial
// NVS updates cannot be loaded as a complete calibration.
static bool saveCalibrationNvs()
{
    if (!joystickPrefs.begin("flytec-joy",false)) { calibrationValid=false; snapshot.calibrationValid=false; return false; }
    bool ok = joystickPrefs.putBool("valid",false) != 0;
    if (!ok) { joystickPrefs.end(); calibrationValid=false; snapshot.calibrationValid=false; return false; }
    ok = (joystickPrefs.putInt("lxmin",calibration.leftX.minimum) != 0) && ok; ok = (joystickPrefs.putInt("lxctr",calibration.leftX.centre) != 0) && ok; ok = (joystickPrefs.putInt("lxmax",calibration.leftX.maximum) != 0) && ok;
    ok = (joystickPrefs.putInt("lymin",calibration.leftY.minimum) != 0) && ok; ok = (joystickPrefs.putInt("lyctr",calibration.leftY.centre) != 0) && ok; ok = (joystickPrefs.putInt("lymax",calibration.leftY.maximum) != 0) && ok;
    ok = (joystickPrefs.putInt("rxmin",calibration.rightX.minimum) != 0) && ok; ok = (joystickPrefs.putInt("rxctr",calibration.rightX.centre) != 0) && ok; ok = (joystickPrefs.putInt("rxmax",calibration.rightX.maximum) != 0) && ok;
    ok = (joystickPrefs.putInt("rymin",calibration.rightY.minimum) != 0) && ok; ok = (joystickPrefs.putInt("ryctr",calibration.rightY.centre) != 0) && ok; ok = (joystickPrefs.putInt("rymax",calibration.rightY.maximum) != 0) && ok;
    ok = (joystickPrefs.putInt("dead",calibration.deadZone) != 0) && ok;
    ok = (joystickPrefs.putUChar("layout",(uint8_t)selectedLayout) != 0) && ok; ok = (joystickPrefs.putUChar("override",(uint8_t)selectedOverride) != 0) && ok;
    if (ok && calibrationValid) ok = joystickPrefs.putBool("valid",true) != 0;
    joystickPrefs.end();
    if (!ok) { calibrationValid=false; snapshot.calibrationValid=false; }
    return ok;
}
// Restore saved controls or fail closed to default ranges with calibration invalid.
static void loadCalibrationNvs()
{
    joystickPrefs.begin("flytec-joy",true);
    const bool saved=joystickPrefs.getBool("valid",false);
    if(saved){
      calibration.leftX={joystickPrefs.getInt("lxmin",0),joystickPrefs.getInt("lxctr",2048),joystickPrefs.getInt("lxmax",4095)};
      calibration.leftY={joystickPrefs.getInt("lymin",0),joystickPrefs.getInt("lyctr",2048),joystickPrefs.getInt("lymax",4095)};
      calibration.rightX={joystickPrefs.getInt("rxmin",0),joystickPrefs.getInt("rxctr",2048),joystickPrefs.getInt("rxmax",4095)};
      calibration.rightY={joystickPrefs.getInt("rymin",0),joystickPrefs.getInt("ryctr",2048),joystickPrefs.getInt("rymax",4095)};
    }
    calibration.deadZone=constrain(joystickPrefs.getInt("dead",65),10,120);
    const uint8_t layout=joystickPrefs.getUChar("layout",0),ov=joystickPrefs.getUChar("override",0);
    joystickPrefs.end();
    if(layout<=1)selectedLayout=(ControlLayout)layout;
    if(ov<=1)selectedOverride=(AutopilotOverride)ov;
    calibrationValid=saved&&fullCalibrationValid(calibration);
    if(!calibrationValid) calibration={{0,2048,4095},{0,2048,4095},{0,2048,4095},{0,2048,4095},calibration.deadZone};
}

// --------------------------------------------------
// RAW VALUE LIMITING
// --------------------------------------------------

// Clamp one ADC sample into the supported 12-bit input range.
static int limitRaw(int value)
{
    return constrain(value, ADC_MINIMUM, ADC_MAXIMUM);
}

// --------------------------------------------------
// NORMALISE ONE AXIS
// --------------------------------------------------

// Convert one bounded ADC sample to signed -1000..1000 units using this axis's
// asymmetric centre/endpoints and the configured dead zone; invalid calibration
// ranges and movements inside the dead zone return neutral.
static int16_t normaliseAxis(
    int raw,
    const AxisCalibration &axis,
    int deadZone)
{
    // Limit the incoming ADC value.
    raw = limitRaw(raw);

    // Calculate the positive range after the dead zone.
    int positiveRange = axis.maximum - axis.centre - deadZone;

    // Calculate the negative range after the dead zone.
    int negativeRange = axis.centre - axis.minimum - deadZone;

    // Reject invalid calibration.
    if (positiveRange <= 0 || negativeRange <= 0)
    {
        return 0;
    }

    // Calculate the distance from the centre.
    int difference = raw - axis.centre;

    // Ignore small movements around the centre.
    if (abs(difference) <= deadZone)
    {
        return 0;
    }

    float result = 0.0f;

    if (difference > 0)
    {
        // Scale positive movement.
        result = (float)(difference - deadZone) /
                 (float)positiveRange;
    }
    else
    {
        // Scale negative movement.
        result = (float)(difference + deadZone) /
                 (float)negativeRange;
    }

    // Restrict the result to -1.0 through +1.0.
    result = constrain(result, -1.0f, 1.0f);

    // Convert to -1000 through +1000.
    return (int16_t)(result * 1000.0f);
}

// --------------------------------------------------
// NORMALISE ALL FOUR AXES
// --------------------------------------------------

// Normalize all four ADC channels using their independent calibration endpoints.
static JoystickValues normaliseAll(const JoystickRaw &raw)
{
    JoystickValues result;

    // Convert left horizontal axis.
    result.leftX = normaliseAxis(
        raw.leftX,
        calibration.leftX,
        calibration.deadZone
    );

    // Convert left vertical axis.
    result.leftY = normaliseAxis(
        raw.leftY,
        calibration.leftY,
        calibration.deadZone
    );

    // Convert right horizontal axis.
    result.rightX = normaliseAxis(
        raw.rightX,
        calibration.rightX,
        calibration.deadZone
    );

    // Convert right vertical axis.
    result.rightY = normaliseAxis(
        raw.rightY,
        calibration.rightY,
        calibration.deadZone
    );

    return result;
}

// --------------------------------------------------
// NEUTRAL CHECK
// --------------------------------------------------

// Require every normalized axis to remain inside the neutral-motion threshold.
static bool valuesAreNeutral(const JoystickValues &v)
{
    // All four axes must be inside this normalised range.
    const int limit = 90;

    return abs(v.leftX) <= limit &&
           abs(v.leftY) <= limit &&
           abs(v.rightX) <= limit &&
           abs(v.rightY) <= limit;
}

// --------------------------------------------------
// UPDATE ENDPOINT CAPTURE
// --------------------------------------------------

// Track per-axis extrema while calibration mode is capturing stick travel.
static void updateEndpointCapture(const JoystickRaw &raw)
{
    // Record the smallest left X reading.
    capturedMinimum.leftX =
        min(capturedMinimum.leftX, raw.leftX);

    // Record the largest left X reading.
    capturedMaximum.leftX =
        max(capturedMaximum.leftX, raw.leftX);

    // Record the smallest left Y reading.
    capturedMinimum.leftY =
        min(capturedMinimum.leftY, raw.leftY);

    // Record the largest left Y reading.
    capturedMaximum.leftY =
        max(capturedMaximum.leftY, raw.leftY);

    // Record the smallest right X reading.
    capturedMinimum.rightX =
        min(capturedMinimum.rightX, raw.rightX);

    // Record the largest right X reading.
    capturedMaximum.rightX =
        max(capturedMaximum.rightX, raw.rightX);

    // Record the smallest right Y reading.
    capturedMinimum.rightY =
        min(capturedMinimum.rightY, raw.rightY);

    // Record the largest right Y reading.
    capturedMaximum.rightY =
        max(capturedMaximum.rightY, raw.rightY);
        // Display the endpoints currently being measured.
snapshot.calibration.leftX.minimum = capturedMinimum.leftX;
snapshot.calibration.leftX.maximum = capturedMaximum.leftX;

snapshot.calibration.leftY.minimum = capturedMinimum.leftY;
snapshot.calibration.leftY.maximum = capturedMaximum.leftY;

snapshot.calibration.rightX.minimum = capturedMinimum.rightX;
snapshot.calibration.rightX.maximum = capturedMaximum.rightX;

snapshot.calibration.rightY.minimum = capturedMinimum.rightY;
snapshot.calibration.rightY.maximum = capturedMaximum.rightY;
}

// --------------------------------------------------
// VALIDATE ONE AXIS
// --------------------------------------------------

// Verify endpoint travel surrounds the captured center with adequate ADC span.
static bool validAxis(
    int minimum,
    int centre,
    int maximum)
{
    // The minimum must be sufficiently below centre.
    if (centre - minimum < MINIMUM_AXIS_SPAN)
    {
        return false;
    }

    // The maximum must be sufficiently above centre.
    if (maximum - centre < MINIMUM_AXIS_SPAN)
    {
        return false;
    }

    // The values must be in ADC range.
    if (minimum < ADC_MINIMUM || maximum > ADC_MAXIMUM)
    {
        return false;
    }

    return true;
}

// --------------------------------------------------
// INITIALISE JOYSTICK MODULE
// --------------------------------------------------

// Reset volatile control state, load NVS settings and publish calibration validity.
void joystick_begin()
{
    // Clear the latest readings.
    snapshot = {};

    // Start outside calibration mode.
    calibrationMode = false;

    // Disable endpoint capture.
    endpointCapture = false;

    // Reset autopilot override flags.
    manualArmed = false;
    manualModeRequested = false;
    uiNavigationActive = false;
    uiHandbackNeutralRequired = false;

    // Reset command timing and restore the existing full-range boot default.
    lastCommandTime = 0;
    manualSpeed.reset();

    // Load persisted settings; invalid calibration remains fail-closed.
    loadCalibrationNvs();

    // Publish the initial calibration.
    snapshot.calibration = calibration;
    snapshot.calibrationValid = calibrationValid;
}

// --------------------------------------------------
// REGISTER HARDWARE READER
// --------------------------------------------------

// Register the hardware-specific reader for all four analog joystick channels.
void joystick_setReadCallback(JoystickReadCallback callback)
{
    // Store the function that reads physical joystick axes.
    readCallback = callback;
}

// Queue one Slow/Fast profile toggle for the next validated control update.
void joystick_requestSpeedToggle() { manualSpeed.requestToggle(); }
// Report whether the current manual speed profile is the slower sonar-reading mode.
bool joystick_speedSlow() { return manualSpeed.slow(); }

// Revoke propulsion arming when joystick focus moves to menus and require a
// neutral handback before restoring manual control.
void joystick_setUiNavigationActive(bool active)
{
    if (uiNavigationActive == active) return;
    uiNavigationActive = active;
    manualArmed = false;
    manualModeRequested = false;
    if (!active) uiHandbackNeutralRequired = true;
}

// --------------------------------------------------
// CHANGE CONTROL LAYOUT
// --------------------------------------------------

// Persist a recognized TANK/STEERING mapping only while calibration is idle
// and the latest joystick state is neutral; changing the mapping disarms manual
// output so it must be re-armed through the regular neutral-control path.
void joystick_setLayout(ControlLayout layout)
{
    // Only accept recognised layouts.
    if (layout != CONTROL_TANK &&
        layout != CONTROL_STEERING)
    {
        return;
    }

    // Do not change layout while sticks are displaced.
    if (centreState == CENTRE_RUNNING || !joystick_isNeutral())
    {
        return;
    }

    // Require a fresh neutral sample after any layout change.
    manualArmed = false;
    selectedLayout = layout;
    saveCalibrationNvs();
}

// --------------------------------------------------
// GET CONTROL LAYOUT
// --------------------------------------------------

// Return the active TANK or STEERING axis-mapping selection.
ControlLayout joystick_getLayout()
{
    return selectedLayout;
}

// --------------------------------------------------
// CHANGE AUTOPILOT OVERRIDE
// --------------------------------------------------

// Store a recognized autonomous-override policy in NVS; selecting the policy
// does not itself request a manual-mode transition from the Boat.
void joystick_setAutopilotOverride(
    AutopilotOverride behaviour)
{
    // Validate the requested behaviour.
    if (behaviour != OVERRIDE_TEMPORARY &&
        behaviour != OVERRIDE_TO_MANUAL)
    {
        return;
    }

    selectedOverride = behaviour;
    saveCalibrationNvs();
}

// --------------------------------------------------
// GET AUTOPILOT OVERRIDE
// --------------------------------------------------

// Return the configured behavior for an autonomous-to-manual override request.
AutopilotOverride joystick_getAutopilotOverride()
{
    return selectedOverride;
}

// --------------------------------------------------
// ENTER CALIBRATION MODE
// --------------------------------------------------

// Enter local joystick calibration only after Boat STOP is both asserted and
// confirmed; suppress manual output and cancel any partial center/endpoint work.
bool joystick_calibrationEnter()
{
    // Calibration requires a confirmed boat emergency stop.
    if (!boatState.emergencyStop ||
        !boatState.emergencyStopConfirmed)
    {
        return false;
    }

    // Suppress all motor command generation.
    calibrationMode = true;
    centreState = CENTRE_IDLE;
    centreCount = 0;

    // Cancel any previous endpoint capture.
    endpointCapture = false;

    // Reset override state.
    manualArmed = false;
    manualModeRequested = false;

    return true;
}

// --------------------------------------------------
// EXIT CALIBRATION MODE
// --------------------------------------------------

// Leave local calibration only with neutral, readable sticks so the caller can
// safely return to ordinary controls; stop endpoint capture before releasing
// the calibration gate. An already inactive calibration mode is a no-op success.
bool joystick_calibrationExit()
{
    // If calibration was never entered, allow normal screen navigation.
    if (!calibrationMode)
    {
        return true;
    }

    // Do not leave active calibration while a stick is displaced or unreadable.
    if (!joystick_isNeutral())
    {
        return false;
    }

    // Stop collecting endpoint readings.
    endpointCapture = false;

    // Leave calibration mode.
    calibrationMode = false;

    return true;
}

// --------------------------------------------------
// CAPTURE CENTRE POSITION
// --------------------------------------------------

// Start timed center sampling only in stopped calibration mode with a valid reader.
bool joystick_calibrateCentre()
{
    if (!calibrationMode || !readCallback || endpointCapture ||
        centreState == CENTRE_RUNNING || !boatState.emergencyStop ||
        !boatState.emergencyStopConfirmed) return false;
    centreCount = 0;
    centreSampler.start(millis());
    centreState = CENTRE_RUNNING;
    return true;
}

// Sample the center estimator and invalidate persisted calibration until a
// newly captured set of all four axis endpoints is committed.
static void serviceCentre(const JoystickRaw &raw)
{
    if (centreState != CENTRE_RUNNING) return;
    if (!calibrationMode || !boatState.emergencyStop || !boatState.emergencyStopConfirmed) {
        failCentre(); return;
    }
    const int axes[4]={raw.leftX,raw.leftY,raw.rightX,raw.rightY};
    const auto result=centreSampler.sample(millis(),axes,true);
    centreCount=centreSampler.count();
    if(result==CentreSampler::Failed){failCentre();return;}
    if(result!=CentreSampler::Complete)return;
    calibrationValid=false;
    snapshot.calibrationValid=false;
    joystickPrefs.begin("flytec-joy",false);
    const size_t written=joystickPrefs.putBool("valid",false);
    joystickPrefs.end();
    if (!written) { failCentre(); return; }
    calibration.leftX.centre=centreSampler.centre(0);
    calibration.leftY.centre=centreSampler.centre(1);
    calibration.rightX.centre=centreSampler.centre(2);
    calibration.rightY.centre=centreSampler.centre(3);
    snapshot.calibration=calibration;
    centreState=CENTRE_COMPLETE;
}

// --------------------------------------------------
// START ENDPOINT CAPTURE
// --------------------------------------------------

// Begin four-axis endpoint capture from a successful initial hardware sample.
bool joystick_beginEndpointCapture()
{
    // Endpoint capture requires calibration mode.
    if (!calibrationMode || !readCallback || centreState != CENTRE_COMPLETE ||
        !boatState.emergencyStop || !boatState.emergencyStopConfirmed)
    {
        return false;
    }

    // Read the initial positions.
    JoystickRaw raw;

    if (!readCallback(raw))
    {
        return false;
    }

    // Start each minimum at the current reading.
    capturedMinimum = raw;

    // Start each maximum at the current reading.
    capturedMaximum = raw;

    // Enable continuous endpoint recording.
    endpointCapture = true;

    return true;
}

// --------------------------------------------------
// FINISH ENDPOINT CAPTURE
// --------------------------------------------------

// Validate and persist all four captured ranges atomically or retain the old invalid state.
bool joystick_endEndpointCapture()
{
    // There must be an active capture.
    if (!calibrationMode || !endpointCapture || !boatState.emergencyStop ||
        !boatState.emergencyStopConfirmed)
    {
        return false;
    }

    // Stop collecting new readings.
    endpointCapture = false;

    // Validate the left X axis.
    bool leftXValid = validAxis(
        capturedMinimum.leftX,
        calibration.leftX.centre,
        capturedMaximum.leftX
    );

    // Validate the left Y axis.
    bool leftYValid = validAxis(
        capturedMinimum.leftY,
        calibration.leftY.centre,
        capturedMaximum.leftY
    );

    // Validate the right X axis.
    bool rightXValid = validAxis(
        capturedMinimum.rightX,
        calibration.rightX.centre,
        capturedMaximum.rightX
    );

    // Validate the right Y axis.
    bool rightYValid = validAxis(
        capturedMinimum.rightY,
        calibration.rightY.centre,
        capturedMaximum.rightY
    );

    // Reject the entire capture if any axis is invalid.
    if (!leftXValid || !leftYValid ||
        !rightXValid || !rightYValid)
    {
        snapshot.calibration = calibration;
        snapshot.calibrationValid = calibrationValid;
        return false;
    }

    // Commit the new minimum and maximum values.
    calibration.leftX.minimum = capturedMinimum.leftX;
    calibration.leftX.maximum = capturedMaximum.leftX;

    calibration.leftY.minimum = capturedMinimum.leftY;
    calibration.leftY.maximum = capturedMaximum.leftY;

    calibration.rightX.minimum = capturedMinimum.rightX;
    calibration.rightX.maximum = capturedMaximum.rightX;

    calibration.rightY.minimum = capturedMinimum.rightY;
    calibration.rightY.maximum = capturedMaximum.rightY;

    // Calibration becomes valid only after all four axes pass validation.
    calibrationValid = true;
    snapshot.calibration = calibration;
    snapshot.calibrationValid = true;
    if (!saveCalibrationNvs()) {
        calibrationValid=false;
        snapshot.calibrationValid=false;
        return false;
    }
    return true;
}

// --------------------------------------------------
// SET DEAD ZONE
// --------------------------------------------------

// Set and persist the bounded ADC dead zone used by all four normalized axes.
void joystick_setDeadZone(int deadZone)
{
    // Match the calibration screen slider: 10 to 120 ADC counts.
    calibration.deadZone = constrain(deadZone, 10, 120);
    snapshot.calibration = calibration;
    saveCalibrationNvs();
}

// --------------------------------------------------
// RETURN CURRENT SNAPSHOT
// --------------------------------------------------

// Return a stable copy of readings, calibration state and capture progress.
JoystickSnapshot joystick_getSnapshot()
{
    // Return a copy of the latest readings and settings.
    JoystickSnapshot result = snapshot;

    // Include current calibration flags.
    result.calibrationMode = calibrationMode;
    result.calibrationValid = calibrationValid;
    result.endpointCapture = endpointCapture;
    result.centreCaptureState = centreState;
    result.centreSamples = centreCount;

    return result;
}

// --------------------------------------------------
// CHECK NEUTRAL POSITION
// --------------------------------------------------

// Report neutral only when the latest physical joystick sample is valid.
bool joystick_isNeutral()
{
    // Invalid readings cannot be considered neutral.
    if (!snapshot.readingsValid)
    {
        return false;
    }

    return snapshot.neutral;
}

// --------------------------------------------------
// GET NORMALISED VALUES
// --------------------------------------------------

// Return the latest four normalized stick values without performing a hardware read.
JoystickValues joystick_getValues()
{
    return snapshot.values;
}

// --------------------------------------------------
// MAIN JOYSTICK UPDATE
// --------------------------------------------------

// Sample and validate all axes, service calibration/menu gates, then send only
// rate-limited manual or mission-stick commands allowed by current interlocks.
void joystick_update()
{
    // Never queue a speed change across an invalid sample, menu or STOP gate.
    const bool speedChangeRequested = manualSpeed.takeRequest();
    if (!boatState.emergencyStop || !boatState.emergencyStopConfirmed) {
        failCentre(); endpointCapture=false;
    }
    // A valid hardware callback is required.
    if (readCallback == nullptr)
    {
        manualArmed = false;
        failCentre(); endpointCapture=false;
        snapshot.readingsValid = false;
        snapshot.neutral = false;
        return;
    }

    // Read all four physical axes.
    JoystickRaw raw;

    if (!readCallback(raw))
    {
        // Mark readings invalid.
        manualArmed = false;
        failCentre(); endpointCapture=false;
        snapshot.readingsValid = false;
        snapshot.neutral = false;

        // Never send a motor command after a failed read.
        return;
    }

    // Reject ADC values outside the expected range.
    if (raw.leftX < ADC_MINIMUM || raw.leftX > ADC_MAXIMUM ||
        raw.leftY < ADC_MINIMUM || raw.leftY > ADC_MAXIMUM ||
        raw.rightX < ADC_MINIMUM || raw.rightX > ADC_MAXIMUM ||
        raw.rightY < ADC_MINIMUM || raw.rightY > ADC_MAXIMUM)
    {
        manualArmed = false;
        failCentre(); endpointCapture=false;
        snapshot.readingsValid = false;
        snapshot.neutral = false;
        return;
    }

    serviceCentre(raw);
    // Store raw readings.
    snapshot.raw = raw;

    // Convert raw values to motor-control values.
    snapshot.values = normaliseAll(raw);

    // Mark the readings valid.
    snapshot.readingsValid = true;

    // Calculate neutral status.
    snapshot.neutral = valuesAreNeutral(snapshot.values);

    // Publish current calibration.
    snapshot.calibration = calibration;

    // Collect endpoint readings when requested.
    if (endpointCapture)
    {
        updateEndpointCapture(raw);
    }
    const auto missionPhase=boatRadio_missionPhase();

    // A visible menu takes the sticks away from propulsion. Keep sending
    // neutral mission-stick evidence in every phase so a menu cannot retain a
    // previous override command or starve a prepared mission's neutral lease.
    if (uiNavigationActive)
    {
        manualArmed = false;
        manualModeRequested = false;
        if (!calibrationMode && calibrationValid && snapshot.readingsValid)
            boatRadio_sendMissionSticks(0, 0, snapshot.neutral);
        return;
    }

    // A menu may close while a stick is still held. Require all four axes to
    // return to their calibrated neutral positions before restoring controls.
    if (uiHandbackNeutralRequired)
    {
        if (!snapshot.neutral)
        {
            manualArmed = false;
            return;
        }
        uiHandbackNeutralRequired = false;
        manualArmed = false;
    }

    // --------------------------------------------------
    // Send neutral evidence while stopped/prepared, never a motor command.
    if(!calibrationMode&&calibrationValid&&snapshot.readingsValid&&missionPhase!=MC_OVERRIDE_ACTIVE)
        boatRadio_sendMissionSticks(0,0,snapshot.neutral);
    // SAFETY GATES
    if(calibrationMode || !calibrationValid || !boatRadio_isConnected() ||
       !boatState.radioConnected || boatState.emergencyStop ||
       !boatState.emergencyStopConfirmed || boatState.failsafeActive ||
       !boatState.actuatorSafetyReady)
    {
        manualArmed=false;manualModeRequested=false;return;
    }
    const bool temporary=boatRadio_missionFeedbackFresh()&&missionPhase==MC_OVERRIDE_ACTIVE;
    if(!temporary)overrideMoved=false;
    if(boatState.mode!=MODE_MANUAL&&!temporary){
        manualArmed=false;
        if(boatRadio_missionFeedbackFresh()&&(missionPhase==MC_OUTBOUND||missionPhase==MC_RETURNING)&&
           !snapshot.neutral&&!manualModeRequested)
            manualModeRequested=boatRadio_missionControl(selectedOverride==OVERRIDE_TO_MANUAL?MCTRL_SWITCH_MANUAL:MCTRL_TEMP_OVERRIDE);
        if(snapshot.neutral)manualModeRequested=false;
        return;
    }
    if(!temporary&&!boatRadio_manualModeConfirmed()){manualArmed=false;return;}
    // A speed change is local only, after fresh neutral input and confirmed
    // primary manual status with no reported active motors. Require a new
    // neutral arming sample and do not transmit motion on the changing tick.
    if (manualSpeed.toggleIfAllowed(speedChangeRequested,
            remote_manual_speed::mayToggle(snapshot.neutral,
                boatRadio_primaryConnected(),
                boatState.radioActiveLink == RADIO_UI_NRF_PRIMARY,
                !temporary && boatRadio_manualModeConfirmed(),
                !boatState.motorLeftActive && !boatState.motorRightActive,
                temporary))) {
        manualArmed = false;
        return;
    }
    if(temporary){
        manualArmed=false;
        if(!snapshot.neutral)overrideMoved=true;
        if(snapshot.neutral&&overrideMoved&&millis()-lastResumeAttempt>=1000U){
            lastResumeAttempt=millis();boatRadio_missionControl(MCTRL_RESUME);
        }
    }
    manualModeRequested=false;
    // After startup, STOP, calibration, radio fault or mode change, require
    // neutral sticks before a subsequent displacement can command movement.
    if(!temporary&&!manualArmed){
        if(snapshot.neutral)manualArmed=true;
        return;
    }

    // --------------------------------------------------
    // COMMAND RATE LIMIT
    // --------------------------------------------------

    uint32_t now = millis();

    if (now - lastCommandTime < COMMAND_INTERVAL_MS)
    {
        return;
    }

    lastCommandTime = now;

    // --------------------------------------------------
    // CALCULATE MOTOR OUTPUTS
    // --------------------------------------------------

    int16_t leftMotor = 0;
    int16_t rightMotor = 0;

    if (selectedLayout == CONTROL_TANK)
    {
        // Left stick controls the left motor.
        leftMotor = -snapshot.values.leftY;

        // Right stick controls the right motor.
        rightMotor = -snapshot.values.rightY;
    }
    else
    {
        // Left Y controls throttle.
        int16_t throttle = -snapshot.values.leftY;

        // Right X controls steering.
        int16_t steering = snapshot.values.rightX;

        // Mix throttle and steering.
        leftMotor = throttle + steering;
        rightMotor = throttle - steering;

        // Restrict both outputs.
        leftMotor = constrain(leftMotor, -1000, 1000);
        rightMotor = constrain(rightMotor, -1000, 1000);
    }

    // Apply the same signed local scale to both manually driven paths, after
    // mixing; autonomous mission/RTH motor generation is not changed.
    leftMotor = manualSpeed.scale(leftMotor);
    rightMotor = manualSpeed.scale(rightMotor);

    // Failed transmission requires a fresh neutral sample before retrying motion.
    if(temporary){boatRadio_sendMissionSticks(leftMotor,rightMotor,snapshot.neutral);return;}
    if(!boatCommands_setManualMotors(leftMotor, rightMotor))manualArmed=false;
}
