// Flowtoys Connect Bridge - Serial module
// Needs bridge firmware 2.x (component protocol).
//
// Every value of a group is sent on its own when it changes, e.g.
//   group3.brightness 0.5      group3.wakeUp      sync.start
// "Global group" maps to the bridge's "all" target, "Group N" to "groupN".
// Page and mode are 1-based, all adjust values are 0..1.

var parameterPath = local.parameters;
var valuesPath = local.values;
var wakeUpTrigger = parameterPath.power.wakeUp;
var powerOffTrigger = parameterPath.power.powerOff;
var startSyncTrigger = parameterPath.sync.start;
var stopSyncTrigger = parameterPath.sync.stop;
var resetSyncTrigger = parameterPath.sync.reset;
var numberOfGroupsParameter = parameterPath.numberOfGroups;
var updateRateParameter = parameterPath.updateRate;
var maxBrightnessParameter = parameterPath.maxBrightness;

var maxGroups = 20;
var globalGroupName = "Global group";
var globalGroupContainerName = "";
var groupPrefix = "Group ";

// Pending changes, as "target|param" (e.g. "group3|brightness")
var dirtyKeys = [];

// Module value name -> bridge parameter name
var valueNames = ["page", "mode", "enableAdjust", "brightness", "hue", "saturation", "speed", "density"];
var bridgeNames = ["page", "mode", "adjust", "brightness", "hue", "saturation", "speed", "density"];


function init() {
	globalGroupContainerName = toLowerCamelCase(globalGroupName);

	updateRate();
	createGroups();
}

function update() {
	if (dirtyKeys.length == 0) return;
	if (!canSend()) return; // keep pending changes until the bridge can be reached

	var keys = dirtyKeys;
	dirtyKeys = [];

	// "all" first, then single groups. A value just sent to "all" already
	// reached every group, so the same value for single groups is skipped.
	var allParams = [];
	for (var i = 0; i < keys.length; i++) {
		var parts = keys[i].split("|");
		if (parts[0] == "all") {
			allParams.push(parts[1]);
			sendGroupValue(parts[0], parts[1]);
		}
	}

	for (var i = 0; i < keys.length; i++) {
		var parts = keys[i].split("|");
		if (parts[0] == "all") continue;
		if (allParams.indexOf(parts[1]) > -1) continue;
		sendGroupValue(parts[0], parts[1]);
	}
}

function moduleParameterChanged(param) {
	if (isActivityTrigger(param)) return;

	if (param.is(wakeUpTrigger)) {
		wakeUp(0);
	} else if (param.is(powerOffTrigger)) {
		powerOff(0);
	} else if (param.is(startSyncTrigger)) {
		startSync();
	} else if (param.is(stopSyncTrigger)) {
		stopSync();
	} else if (param.is(resetSyncTrigger)) {
		resetSync();
	} else if (param.is(numberOfGroupsParameter)) {
		createGroups();
	} else if (param.is(updateRateParameter)) {
		updateRate();
	} else if (param.is(maxBrightnessParameter)) {
		resendBrightness();
	}
}

function moduleValueChanged(param) {
	if (isActivityTrigger(param)) return;

	var groupContainerName = param.getParent().getParent().name;
	var bridgeName = getBridgeName(param.name);
	if (bridgeName == "") return;

	markDirty(getTarget(groupContainerName), bridgeName);

	// Mirror global changes in the single groups, so the UI shows what the props do.
	if (groupContainerName == globalGroupContainerName) {
		updateGlobalParameterForAllGroups(param.getParent().name, param.name, param.get());
	}
}


// Lines sent back by the bridge: replies, feedback ("rf.ok 0") and debug output ("# ...").
function dataReceived(data) {
	// if (local.parameters.logIncoming.get()) script.log("Bridge : " + data);
}


////////////////////////
// Sending
////////////////////////

function sendGroupValue(target, bridgeName) {
	var groupC = valuesPath.getChild(getContainerName(target));
	if (groupC == undefined) return;

	var value;
	if (bridgeName == "page") value = groupC.mode.page.get();
	else if (bridgeName == "mode") value = groupC.mode.mode.get();
	else if (bridgeName == "adjust") value = groupC.adjust.enableAdjust.get() ? 1 : 0;
	else if (bridgeName == "brightness") value = groupC.adjust.brightness.get() * maxBrightnessParameter.get();
	else value = groupC.adjust.getChild(bridgeName).get();

	sendCommand(target + "." + bridgeName, [value]);
}

// Max brightness scales every group's brightness, so re-send them.
function resendBrightness() {
	if (numberOfGroupsParameter.get() == 0) {
		markDirty("all", "brightness");
		return;
	}
	for (var i = 1; i <= numberOfGroupsParameter.get(); i++) markDirty("group" + i, "brightness");
}

function markDirty(target, bridgeName) {
	var key = target + "|" + bridgeName;
	if (dirtyKeys.indexOf(key) == -1) dirtyKeys.push(key);
}

function canSend() {
	return local.parameters.isConnected.get();
}

// "group3.brightness 0.5", "group3.wakeUp"
function sendCommand(path, args) {
	if (!canSend()) {
		script.logWarning("Bridge not connected, not sent : " + path);
		return;
	}

	var line = path;
	for (var i = 0; i < args.length; i++) line += (i == 0 ? " " : ",") + formatNumber(args[i]);
	local.send(line + "\n");
}

function formatNumber(v) {
	if (v === true) return "1";
	if (v === false) return "0";
	return "" + (Math.round(v * 1000) / 1000);
}


////////////////////////
// Groups
////////////////////////

function updateGlobalParameterForAllGroups(containerName, parameterName, value) {
	for (var i = 1; i <= numberOfGroupsParameter.get(); i++) {
		var groupC = valuesPath.getChild(toLowerCamelCase(groupPrefix + i));
		if (groupC == undefined) continue;
		groupC.getChild(containerName).getChild(parameterName).set(value);
	}
}

function createGroups() {
	createGroup(globalGroupName);

	for (var i = 1; i <= numberOfGroupsParameter.get(); i++) {
		createGroup(groupPrefix + i);
	}

	removeGroups();
}

function createGroup(groupName) {
	if (groupExists(groupName)) return;

	var groupC = valuesPath.addContainer(groupName);
	groupC.setCollapsed(true);

	var modeC = groupC.addContainer("Mode");

	var page = modeC.addIntParameter("Page", "Page", 1, 1, 13);
	page.setAttribute("alwaysNotify", true);
	page.setAttribute("saveValueOnly", false);

	var mode = modeC.addIntParameter("Mode", "Mode", 1, 1, 50);
	mode.setAttribute("alwaysNotify", true);
	mode.setAttribute("saveValueOnly", false);

	var adjustC = groupC.addContainer("Adjust");
	adjustC.setCollapsed(true);

	var enableAdjust = adjustC.addBoolParameter("Enable Adjust", "Enable the adjusts.", false);
	enableAdjust.setAttribute("alwaysNotify", true);
	enableAdjust.setAttribute("saveValueOnly", false);

	var brightness = adjustC.addFloatParameter("Brightness", "Brightness adjust", 1, 0, 1);
	brightness.setAttribute("alwaysNotify", true);
	brightness.setAttribute("saveValueOnly", false);

	var hue = adjustC.addFloatParameter("Hue", "Hue adjust", 0, 0, 1);
	hue.setAttribute("alwaysNotify", true);
	hue.setAttribute("saveValueOnly", false);

	var saturation = adjustC.addFloatParameter("Saturation", "Saturation adjust", 1, 0, 1);
	saturation.setAttribute("alwaysNotify", true);
	saturation.setAttribute("saveValueOnly", false);

	var speed = adjustC.addFloatParameter("Speed", "Speed adjust", 0.5, 0, 1);
	speed.setAttribute("alwaysNotify", true);
	speed.setAttribute("saveValueOnly", false);

	var density = adjustC.addFloatParameter("Density", "Density adjust", 0.5, 0, 1);
	density.setAttribute("alwaysNotify", true);
	density.setAttribute("saveValueOnly", false);

	script.log("Created Group " + groupName);
}

function removeGroups() {
	for (var i = numberOfGroupsParameter.get() + 1; i <= maxGroups; i++) {
		valuesPath.removeContainer(groupPrefix + i);
	}
}


////////////////////////
// Commands callbacks
////////////////////////

function wakeUp(group) {
	script.log("Wake up");
	sendCommand(getTargetForGroupID(group) + ".wakeUp", []);
}

function powerOff(group) {
	script.log("Power off");
	sendCommand(getTargetForGroupID(group) + ".powerOff", []);
}

function startSync() {
	script.log("Start sync");
	sendCommand("sync.start", []);
}

function stopSync() {
	script.log("Stop sync");
	sendCommand("sync.stop", []);
}

function resetSync() {
	script.log("Reset sync");
	sendCommand("sync.clear", []);
}

function changeMode(groupID, page, mode) {
	var groupC = getGroupContainer(groupID);
	if (groupC == undefined) return;

	groupC.mode.page.set(page);
	groupC.mode.mode.set(mode);
}

function changeModeAndAdjust(groupID, page, mode, enableAdjust, brightness, hue, saturation, speed, density) {
	var groupC = getGroupContainer(groupID);
	if (groupC == undefined) return;

	groupC.mode.page.set(page);
	groupC.mode.mode.set(mode);

	groupC.adjust.enableAdjust.set(enableAdjust);
	groupC.adjust.brightness.set(brightness);
	groupC.adjust.hue.set(hue);
	groupC.adjust.saturation.set(saturation);
	groupC.adjust.speed.set(speed);
	groupC.adjust.density.set(density);
}

function adjust(groupID, adjustType, value) {
	var groupC = getGroupContainer(groupID);
	if (groupC == undefined) return;

	groupC.adjust[adjustType].set(value);
	groupC.adjust.enableAdjust.set(true);
}

function enableAdjust(groupID, value) {
	var groupC = getGroupContainer(groupID);
	if (groupC == undefined) return;

	groupC.adjust.enableAdjust.set(value);
}

function setColor(groupID, color) {
	var groupC = getGroupContainer(groupID);
	if (groupC == undefined) return;

	var hsv = rgb2hsv(color[0], color[1], color[2]);

	groupC.adjust.hue.set(hsv[0]);
	groupC.adjust.saturation.set(hsv[1]);
	groupC.adjust.brightness.set(hsv[2]);

	groupC.mode.page.set(3);
	groupC.mode.mode.set(8);
	groupC.adjust.enableAdjust.set(true);
}


////////////////////////
// Helpers
////////////////////////

function isActivityTrigger(param) {
	if (local.outActivity != undefined && param.is(local.outActivity)) return true;
	if (local.inActivity != undefined && param.is(local.inActivity)) return true;
	return false;
}

function getBridgeName(valueName) {
	var index = valueNames.indexOf(valueName);
	return index > -1 ? bridgeNames[index] : "";
}

// "globalGroup" -> "all", "group3" -> "group3"
function getTarget(groupContainerName) {
	return groupContainerName == globalGroupContainerName ? "all" : groupContainerName;
}

function getContainerName(target) {
	return target == "all" ? globalGroupContainerName : target;
}

function getTargetForGroupID(groupID) {
	return groupID == 0 ? "all" : "group" + groupID;
}

function rgb2hsv(r, g, b) {
	var max = Math.max(Math.max(r, g), b);
	var min = Math.min(Math.min(r, g), b);
	var h, s, v = max;

	var d = max - min;
	s = max == 0 ? 0 : d / max;

	if (max == min) {
		h = 0; // achromatic
	} else {
		if (max == r) h = (g - b) / d + (g < b ? 6 : 0);
		else if (max == g) h = (b - r) / d + 2;
		else if (max == b) h = (r - g) / d + 4;

		h /= 6;
	}

	return [h, s, v];
}

function groupExists(groupName) {
	return valuesPath.getChild(toLowerCamelCase(groupName)) != undefined;
}

function getGroupContainer(groupID) {
	var groupName = (groupID == 0) ? globalGroupName : groupPrefix + groupID;
	var groupC = valuesPath.getChild(toLowerCamelCase(groupName));
	if (groupC == undefined) script.logWarning("Group " + groupID + " does not exist, increase \"Number of groups\"");
	return groupC;
}

function toLowerCamelCase(s) {
	var segments = s.split(" ");
	var result = segments[0].toLowerCase();

	for (var i = 1; i < segments.length; i++) {
		result += capitalize(segments[i]);
	}

	return result;
}

function capitalize(s) {
	if (typeof s !== 'string') return '';
	return s.charAt(0).toUpperCase() + s.substring(1, s.length);
}

function updateRate() {
	script.setUpdateRate(updateRateParameter.get());
}
