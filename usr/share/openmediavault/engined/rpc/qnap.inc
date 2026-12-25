<?php
/**
 * This file is part of openmediavault-qnap.
 *
 * openmediavault-qnap is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * any later version.
 *
 * openmediavault-qnap is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with openmediavault-qnap. If not, see <http://www.gnu.org/licenses/>.
 */

class OMVRpcServiceQnap extends \OMV\Rpc\ServiceAbstract
{
	// A locate request stops by itself after this long.
	const LOCATE_SECONDS = 600;

	public function getName()
	{
		return "Qnap";
	}

	public function initialize()
	{
		$this->registerMethod("getSettings");
		$this->registerMethod("getFanSettings");
		$this->registerMethod("setFanSettings");
		$this->registerMethod("getHardwareSettings");
		$this->registerMethod("setFrontPanelSettings");
		$this->registerMethod("setPowerSettings");
		$this->registerMethod("setDriverSettings");
		$this->registerMethod("setButtonSettings");
		$this->registerMethod("getTasks");
		$this->registerMethod("getResetActions");
		$this->registerMethod("setupDrivers");
		$this->registerMethod("getStatus");
		$this->registerMethod("getOverview");
		$this->registerMethod("getDevice");
		$this->registerMethod("getProcessorMemory");
		$this->registerMethod("getExpansion");
		$this->registerMethod("getGauges");
		$this->registerMethod("getSlots");
		$this->registerMethod("locate");
		$this->registerMethod("getStatusGroups");
		$this->registerMethod("getFanSensors");
		$this->registerMethod("getFanChoices");
		$this->registerMethod("setFanSensor");
		$this->registerMethod("removeFanSensor");
		$this->registerMethod("resetFanMap");
		$this->registerMethod("exportFanMap");
		$this->registerMethod("importFanMap");
	}

	public function getSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$db = \OMV\Config\Database::getInstance();
		return $db->getAssoc("conf.service.qnap");
	}

	/**
	 * Fan control page: the settings with fan speeds as percent.
	 */
	public function getFanSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$db = \OMV\Config\Database::getInstance();
		$result = $db->getAssoc("conf.service.qnap");
		foreach (["manual", "min", "max"] as $key) {
			$result["{$key}speed"] = (int)round($result["{$key}pwm"] * 100 / 255);
		}
		return $result;
	}

	public function setFanSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setfansettings");
		foreach (["cpu" => gettext("processor"), "sys" => gettext("case"),
				"disk" => gettext("hard disk"), "nvme" => gettext("SSD")] as
				$prefix => $title) {
			if ($params["{$prefix}low"] >= $params["{$prefix}high"]) {
				throw new \OMV\Exception(sprintf(gettext(
					"The %s temperature where the fans go faster must be lower than the full-speed temperature."),
					$title));
			}
		}
		if ($params['minspeed'] > $params['maxspeed']) {
			throw new \OMV\Exception(gettext(
				"The lowest fan power must not be more than the highest fan power."));
		}
		// The page shows percent; the config (and qnapd) use PWM 0-255.
		foreach (["manual", "min", "max"] as $key) {
			$params["{$key}pwm"] = (int)round($params["{$key}speed"] * 255 / 100);
			unset($params["{$key}speed"]);
		}
		return $this->setSubset($params);
	}

	public function getHardwareSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$db = \OMV\Config\Database::getInstance();
		$result = $db->getAssoc("conf.service.qnap");
		$info = $this->qnapd(["info", "--json"]);
		$packages = $info['driver_packages'] ?? [];
		$installed = array_filter(array_column($packages, 'installed'));
		$outdated = array_filter($packages, function($p) {
			return !empty($p['installed']) && $p['installed'] !== $p['bundled'];
		});
		$missing = count($packages) > count($installed);
		if (!empty($info['hwmon']) && $missing) {
			$result['driverstatus'] = gettext(
				"Running, but not installed correctly: click Set up drivers.");
		} else if (!empty($info['hwmon'])) {
			$result['driverstatus'] = empty($outdated) ?
				gettext("Ready ✓") :
				gettext("Ready. A driver update is available: click Set up drivers.");
		} else if (!empty($installed)) {
			$result['driverstatus'] = gettext(
				"Installed but not running: click Set up drivers, or restart the NAS.");
		} else {
			$result['driverstatus'] = gettext(
				"Not set up yet: click Set up drivers below.");
		}
		$result['leds'] = implode(", ", $info['leds'] ?? []);
		// Shows the LCD settings only on models with a front LCD.
		$result['haslcd'] = !empty($info['lcd']);
		$result['rebootefiactive'] = !empty($info['reboot_efi']) ?
			gettext("Yes") : gettext("No");
		// Drives the Set up drivers button: clickable only when needed.
		$result['needssetup'] = empty($info['hwmon']) || $missing ||
			!empty($outdated) || empty($info['headers']);
		$result['headersstatus'] = !empty($info['headers']) ?
			gettext("Ready ✓") :
			gettext("Missing: click Set up drivers.");
		$cards = array_map(function($card) {
			return sprintf("%s (%s, PIC %s)", $card['model'] ?? "",
				$card['name'] ?? "", $card['pic_version'] ?? "?");
		}, $info['qm2'] ?? []);
		$result['qm2cards'] = !empty($cards) ? implode(", ", $cards) :
			gettext("None found");
		return $result;
	}

	/**
	 * One setter per page (Front panel, Power, Drivers); each validates and
	 * stores only that page's fields. They share getHardwareSettings.
	 */
	public function setFrontPanelSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setfrontpanelsettings");
		return $this->setSubset($params);
	}

	public function setButtonSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setbuttonsettings");
		$choices = [
			"usbcopytask" => array_column($this->getTasks([], $context), "uuid"),
			"resettask" => array_column($this->getResetActions([], $context), "uuid")
		];
		foreach ($choices as $key => $uuids) {
			if (!in_array($params[$key], $uuids, TRUE)) {
				throw new \OMV\Exception(gettext(
					"The selected scheduled task no longer exists."));
			}
		}
		return $this->setSubset($params);
	}

	/**
	 * Scheduled Tasks a button can run (Buttons page), "None" first.
	 * qnapd runs the script OMV writes for the task, as the task's user.
	 */
	public function getTasks($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$db = \OMV\Config\Database::getInstance();
		$result = [["uuid" => "", "description" => gettext("None")]];
		foreach ($db->getByFilter("conf.system.cron.job", [
				"operator" => "stringEquals", "arg0" => "type",
				"arg1" => "userdefined"]) as $job) {
			$text = $job->get("comment") ?: $job->get("command");
			if (mb_strlen($text) > 60) {
				$text = mb_substr($text, 0, 57) . "...";
			}
			$result[] = [
				"uuid" => $job->get("uuid"),
				"description" => sprintf("%s (%s)", $text,
					$job->get("username"))
			];
		}
		return $result;
	}

	/**
	 * What holding Reset can do (Buttons page): "None", a clean shutdown or
	 * restart (qnapd runs poweroff or reboot, like OMV's Power menu), then
	 * the Scheduled Tasks.
	 */
	public function getResetActions($params, $context)
	{
		$tasks = $this->getTasks([], $context);
		return array_merge([array_shift($tasks)], [
			["uuid" => "shutdown", "description" => gettext("Shut down the NAS")],
			["uuid" => "reboot", "description" => gettext("Restart the NAS")]
		], $tasks);
	}

	/**
	 * One-click driver setup (Drivers page): install the kernel headers and
	 * the driver packages shipped with the plugin, (re)load the drivers,
	 * load them at boot and turn fan control on.
	 */
	public function setupDrivers($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		\OMV\System\Apt::assertNotLocked();
		$info = $this->qnapd(["info", "--json"]);
		$headers = $info['header_packages'] ?? [];
		// "trixie-backports" when the kernel came from backports.
		$target = $info['header_target'] ?? NULL;
		if (!is_null($target) && !preg_match('/^[a-z]+-backports$/', $target)) {
			throw new \OMV\Exception(sprintf(gettext(
				"Unexpected release name '%s'."), $target));
		}
		$debs = array_column($info['driver_packages'] ?? [], 'path');
		foreach ($headers as $package) {
			if (!preg_match('/^[a-z0-9][a-z0-9.+-]+$/', $package)) {
				throw new \OMV\Exception(sprintf(gettext(
					"Unexpected package name '%s'."), $package));
			}
		}
		foreach ($debs as $path) {
			if (!preg_match('#^/usr/share/openmediavault-qnap/drivers/[a-z0-9-]+_[A-Za-z0-9.+~-]+_all\.deb$#', $path)) {
				throw new \OMV\Exception(sprintf(gettext(
					"Unexpected driver package '%s'."), $path));
			}
		}
		if (empty($debs)) {
			throw new \OMV\Exception(gettext(
				"The driver packages are missing. Reinstall the openmediavault-qnap plugin."));
		}
		return $this->execBgProc(function($bgStatusFilename, $bgOutputFilename)
				use ($headers, $target, $debs, $context) {
			$say = function($text) use ($bgOutputFilename) {
				file_put_contents($bgOutputFilename, "\n" . $text . "\n",
					FILE_APPEND);
			};
			$run = function(array $args) {
				$cmd = new \OMV\System\Process($args);
				$cmd->setQuiet(TRUE);
				try {
					$cmd->execute($output, $exitStatus);
				} catch (\Exception $e) {
					return FALSE;
				}
				return 0 === $exitStatus;
			};
			$apt = function(array $packages, $release = NULL)
					use ($bgOutputFilename) {
				$cmd = new \OMV\System\Process("apt-get", array_merge(
					["--yes", "--no-install-recommends"],
					is_null($release) ? [] : ["-t", $release],
					["install"], $packages));
				$cmd->setRedirect2to1();
				$cmd->setEnv("DEBIAN_FRONTEND", "noninteractive");
				return [$cmd, $this->exec($cmd, $output, $bgOutputFilename),
					$output];
			};
			$say(gettext("Step 1 of 4: The plugin installs the files that it needs to build the drivers (kernel headers) ..."));
			if (!empty($headers) && 0 !== $apt($headers, $target)[1]) {
				$say(gettext("The plugin could not install the kernel headers. Setup continues, but the driver build can fail."));
			}
			$say(gettext("Step 2 of 4: The plugin installs and builds the drivers. This can take a few minutes ..."));
			list($cmd, $exitStatus, $output) = $apt($debs);
			if (0 !== $exitStatus) {
				throw new \OMV\ExecException($cmd, $output, $exitStatus);
			}
			$say(gettext("Step 3 of 4: The plugin starts the drivers. The fans run at full speed for a short time ..."));
			$run(["systemctl", "stop", "qnapd"]);
			$run(["modprobe", "-r", "qm2mod"]);
			$run(["modprobe", "-r", "qnap8528"]);
			$skip = FALSE;
			if (!$run(["modprobe", "qnap8528"])) {
				// Models with an ENE embedded controller fail the chip check.
				$skip = $run(["modprobe", "qnap8528", "skip_hw_check=true"]);
			}
			$run(["modprobe", "qm2mod"]);
			$info = $this->qnapd(["info", "--json"]);
			if (empty($info['hwmon'])) {
				throw new \OMV\Exception(gettext(
					"The drivers are installed, but the hardware driver did not start on this model. Restart the NAS and open this page again. If the driver still does not run, tell us your model in a GitHub issue."));
			}
			$say(gettext("Step 4 of 4: The plugin sets the drivers to load at each start and starts fan control ..."));
			$db = \OMV\Config\Database::getInstance();
			$object = $db->get("conf.service.qnap");
			$object->set("loadmodule", TRUE);
			$object->set("loadqm2", !empty($info['qm2']));
			if ($skip) {
				$object->set("skiphwcheck", TRUE);
			}
			$object->set("enable", TRUE);
			$db->set($object);
			\OMV\Rpc\Rpc::call("Config", "applyChanges",
				["modules" => [], "force" => FALSE], $context);
			$say(gettext("Done. OpenMediaVault now controls the fans, lights and buttons of your NAS. You can close this window."));
			return $output;
		});
	}

	public function setPowerSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setpowersettings");
		return $this->setSubset($params);
	}

	public function setDriverSettings($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setdriversettings");
		return $this->setSubset($params);
	}

	/**
	 * Current fan and temperature readings, as rows of
	 * {type, source, name, label, value, unit}.
	 */
	public function getStatus($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$status = $this->qnapd(["status", "--json"]);
		return $this->friendlyRows($status['rows'] ?? [],
			$status['slots'] ?? []);
	}

	/**
	 * Live bars for the Overview page and dashboard widget, as rows of
	 * {kind, label, level, text, warn}: fan duty per fan group, then each
	 * temperature as a share of the reading that sends the fans to full
	 * speed. level is 0-100 (the bar does not clamp); warn is the level at
	 * which the bar turns to the warning colour (10 degrees below that
	 * limit), 0 for never. text goes through the workbench template
	 * engine, so it holds only numbers and fixed words, never names.
	 */
	public function getOverview($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$status = $this->qnapd(["status", "--json"]);
		$rows = $this->friendlyRows($status['rows'] ?? [],
			$status['slots'] ?? []);
		$duty = function($kind, $label, $value) {
			$known = is_numeric($value);
			return ["kind" => $kind, "label" => $label,
				"level" => $known ? max(0, min(100, (float)$value)) : 0,
				"text" => $known ? sprintf("%d %%", $value) :
					gettext("No reading"),
				"warn" => 0];
		};
		// Each fan group with its power, then the sensors it follows.
		return array_values(array_filter($this->groupRows($status, $rows,
			function($group, $fanRows) use ($duty) {
				return $group['duty'] === NULL && empty($group['fans']) ?
					["kind" => $group['label'], "label" => "", "level" => 0,
						"text" => "", "warn" => 0] :
					$duty($group['label'], gettext("Fan power"),
						$group['duty']);
			},
			function($row, $note) use ($duty) {
				if ($row['type'] === "pwm") {
					return $duty($row['kind'], $row['label'], $row['value']);
				}
				if ($row['type'] !== "temperature") {
					return NULL;
				}
				$value = $row['value'] ?? null;
				$limit = $row['limit'] ?? null;
				if (!is_numeric($value) || !is_numeric($limit) ||
						$limit <= 10) {
					return NULL;
				}
				return ["kind" => "", "label" => $row['label'],
					"level" => max(0, min(100, round(100 * $value / $limit, 1))),
					"text" => sprintf(gettext("%s °C, full speed at %d °C"),
						round($value, 1), $limit),
					"warn" => round(100 * ($limit - 10) / $limit, 1)];
			}, FALSE), function($r) {
				return isset($r['level']);
			}));
	}

	/**
	 * Plain, short names for the Status page and dashboard grid (whose
	 * tiles show about 10 characters): "Processor" instead of
	 * "Package id 0", "Bay 1" instead of "sda", and so on.
	 */
	private function friendlyRows(array $rows, array $slots)
	{
		$kinds = ["fan" => gettext("Fan"), "pwm" => gettext("Fan power"),
			"temperature" => gettext("Temperature"),
			"storage" => gettext("Storage")];
		$bySlotDevice = [];
		foreach ($slots as $slot) {
			if (!empty($slot['device'])) {
				$bySlotDevice[$slot['device']] = $slot;
			}
		}
		$system = count(array_filter($rows, function($r) {
			return ($r['source'] ?? "") === "system";
		}));
		$n = 0;
		foreach ($rows as &$row) {
			$row['kind'] = $kinds[$row['type']] ?? $row['type'];
			$name = $row['name'] ?? "";
			switch ($row['source'] ?? "") {
			case "cpu":
				$row['label'] = gettext("Processor");
				break;
			case "system":
				$n++;
				$row['label'] = $system > 1 ? sprintf(gettext("Case %d"), $n) :
					gettext("Case");
				break;
			case "disk":
				$row['label'] = isset($bySlotDevice[$name]) ?
					$bySlotDevice[$name]['label'] : sprintf(gettext("Disk %s"), $name);
				break;
			case "nvme":
				// SATA SSDs (sdX) share the SSD range with NVMe SSDs.
				if (isset($bySlotDevice[$name])) {
					$row['label'] = $bySlotDevice[$name]['label'];
				} elseif (strncmp($name, "nvme", 4) === 0) {
					$row['label'] = sprintf(gettext("SSD %d"),
						(int)substr($name, 4) + 1);
				} else {
					$row['label'] = sprintf(gettext("Disk %s"), $name);
				}
				break;
			case "qm2":
				if ($row['type'] === "temperature") {
					$row['label'] = preg_replace('/^qm2\.\d+-slot/', 'QM2 slot ',
						$name);
				} else {
					$row['label'] = $row['type'] === "fan" ?
						gettext("QM2 fan") : gettext("QM2 power");
				}
				break;
			case "fan":
				if ($row['type'] === "fan") {
					$row['label'] = sprintf(gettext("Fan %s"),
						preg_replace('/\D/', "", $name));
				} else if ($name === "pwm") {
					$row['label'] = gettext("Fan power");
				} else if (substr($name, -4) === "-pwm") {
					$row['label'] = gettext("QM2 power");
				} else {
					// Fan groups (TS-877): "CPU fans duty" -> "CPU fans".
					$row['label'] = preg_replace('/ duty$/', "",
						$row['label'] ?? $name);
				}
				break;
			case "storage":
				if ($row['value'] === "ok") {
					$row['value'] = gettext("All good");
				}
				break;
			}
		}
		unset($row);
		// By what it is, then by name in natural order (Bay 2 before Bay 10).
		usort($rows, function($a, $b) {
			return strcmp($a['kind'], $b['kind']) ?:
				strnatcasecmp($a['label'] ?? "", $b['label'] ?? "");
		});
		return $rows;
	}

	/**
	 * Device identity as {property, value} rows (System page, dashboard).
	 */
	public function getDevice($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$info = $this->qnapd(["info", "--json"]);
		$rows = [];
		if (!empty($info['bios_version']) && !empty($info['bios_date'])) {
			$info['bios_version'] .= " ({$info['bios_date']})";
		}
		foreach ([
				"model" => gettext("Model"),
				"nickname" => gettext("Name"),
				"serial" => gettext("Serial number"),
				"bios_version" => gettext("BIOS"),
				"fw_version" => gettext("Controller firmware"),
				"manufactured" => gettext("Manufactured"),
				"mainboard_model" => gettext("Mainboard"),
				"backplane_model" => gettext("Backplane"),
			] as $key => $property) {
			if (!empty($info[$key])) {
				$rows[] = ["property" => $property, "value" => $info[$key]];
			}
		}
		foreach ($info['qm2'] ?? [] as $card) {
			$rows[] = [
				"property" => gettext("QM2 card"),
				"value" => sprintf("%s (S/N %s, PIC %s)", $card['model'] ?? "",
					$card['serial'] ?? "?", $card['pic_version'] ?? "?")
			];
		}
		return $rows;
	}

	private static function formatSize($mb)
	{
		return $mb >= 1024 ? sprintf(gettext("%s GB"), round($mb / 1024, 1)) :
			sprintf(gettext("%d MB"), $mb);
	}

	/**
	 * System page, Processor & memory tab: rows {property, value}.
	 */
	public function getProcessorMemory($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$info = $this->qnapd(["info", "--json"]);
		$cpu = $info['cpu'] ?? [];
		$memory = $info['memory'] ?? [];
		$rows = [];
		$add = function($property, $value) use (&$rows) {
			if ($value !== null && $value !== "") {
				$rows[] = ["property" => $property, "value" => $value];
			}
		};
		$add(gettext("Processor"), $cpu['model'] ?? null);
		if (!empty($cpu['cores'])) {
			$add(gettext("Cores"), ($cpu['threads'] ?? 0) > $cpu['cores'] ?
				sprintf(gettext("%d cores, %d threads"), $cpu['cores'], $cpu['threads']) :
				sprintf(gettext("%d cores"), $cpu['cores']));
		}
		if (!empty($cpu['min_mhz']) && !empty($cpu['max_mhz'])) {
			$add(gettext("Clock speed"), sprintf(gettext("%s to %s GHz"),
				round($cpu['min_mhz'] / 1000, 1), round($cpu['max_mhz'] / 1000, 1)));
		}
		$modules = $memory['modules'] ?? [];
		$used = array_filter($modules, function($m) { return !empty($m['size_mb']); });
		if (!empty($used)) {
			$add(gettext("Memory"), sprintf(gettext("%s installed, %d of %d slots used"),
				self::formatSize(array_sum(array_column($used, 'size_mb'))),
				count($used), max(count($modules), $memory['slots'] ?? 0)));
		}
		if (!empty($memory['max_mb'])) {
			$add(gettext("Maximum memory (BIOS)"), self::formatSize($memory['max_mb']));
		}
		if (isset($memory['ecc'])) {
			$add(gettext("Error correction (ECC)"), $memory['ecc'] ?
				gettext("Yes") : gettext("No"));
		}
		foreach ($modules as $n => $m) {
			if (empty($m['size_mb'])) {
				$value = gettext("Empty");
			} else {
				$value = implode(" ", array_filter([self::formatSize($m['size_mb']),
					$m['type'] ?? null, !empty($m['speed']) ?
					sprintf(gettext("%d MT/s"), $m['speed']) : null]));
				if (!empty($m['configured_speed']) && !empty($m['speed']) &&
						$m['configured_speed'] < $m['speed']) {
					$value .= sprintf(gettext(" (runs at %d MT/s)"),
						$m['configured_speed']);
				}
				$maker = implode(" ", array_filter([$m['manufacturer'] ?? null,
					$m['part'] ?? null]));
				if ($maker !== "") {
					$value .= ", " . $maker;
				}
			}
			$add(sprintf(gettext("Memory slot %d"), $n + 1), $value);
		}
		return $rows;
	}

	private static function pcieLink($link)
	{
		if (empty($link)) {
			return "";
		}
		$generations = ["2.5" => "1.0", "5" => "2.0", "8" => "3.0",
			"16" => "4.0", "32" => "5.0", "64" => "6.0"];
		$gts = (string)(float)$link['gts'];
		return sprintf("PCIe %s x%d", $generations[$gts] ?? "{$gts} GT/s",
			$link['width']);
	}

	/**
	 * System page, Expansion tab: PCIe and USB devices with their link,
	 * rows {device, type, link, capable}. "capable" is only filled when
	 * the device could run faster than it does.
	 */
	public function getExpansion($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$info = $this->qnapd(["info", "--json"]);
		$types = [
			"qm2" => gettext("Expansion card"),
			"nvme" => gettext("NVMe SSD"),
			"network" => gettext("Network"),
			"sata" => gettext("SATA controller"),
			"sas" => gettext("SAS controller"),
			"raid" => gettext("RAID controller"),
			"display" => gettext("Graphics"),
			"usb" => gettext("USB controller"),
			"other" => gettext("Other"),
		];
		$rows = [];
		foreach ($info['pci'] ?? [] as $d) {
			$name = $d['name'] ?? $d['address'];
			if (!empty($d['slot'])) {
				$name .= " " . sprintf(gettext("(QM2 slot %d)"), $d['slot']);
			} elseif (!empty($d['card']) && $d['kind'] !== "qm2") {
				$name .= " " . gettext("(on the QM2 card)");
			}
			if (!empty($d['interface'])) {
				$name .= " ({$d['interface']})";
			}
			$link = self::pcieLink($d['link']);
			$capable = self::pcieLink($d['max_link'] ?? null);
			$rows[] = ["device" => $name,
				"type" => $types[$d['kind']] ?? $types['other'],
				"link" => $link,
				"capable" => $capable !== $link ? $capable : ""];
		}
		$usbTypes = [
			"storage" => gettext("USB storage"),
			"hid" => gettext("USB keyboard, mouse or UPS"),
			"network" => gettext("USB network"),
			"audio" => gettext("USB audio"),
			"camera" => gettext("USB camera"),
			"printer" => gettext("USB printer"),
			"wireless" => gettext("USB wireless"),
			"other" => gettext("USB device"),
		];
		foreach ($info['usb'] ?? [] as $d) {
			$mbps = $d['mbps'] ?? 0;
			$link = $mbps >= 5000 ? sprintf(gettext("USB 3 (%d Gb/s)"), $mbps / 1000) :
				($mbps >= 480 ? gettext("USB 2 (480 Mb/s)") :
				($mbps > 0 ? sprintf(gettext("USB 1 (%d Mb/s)"), $mbps) : ""));
			$rows[] = ["device" => $d['name'],
				"type" => $usbTypes[$d['kind']] ?? $usbTypes['other'],
				"link" => $link, "capable" => ""];
		}
		return $rows;
	}

	/**
	 * Flat values for the dashboard gauges: fanduty, qm2duty (%) and the
	 * hottest cpu, system, disk, nvme, qm2 temperature (null if absent).
	 */
	public function getGauges($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$status = $this->qnapd(["status", "--json"]);
		return $status['gauges'] ?? new \stdClass();
	}

	/**
	 * Drive bays and QM2 slots as qnapd reports them (Disks page).
	 */
	public function getSlots($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$status = $this->qnapd(["status", "--json"]);
		$states = ["off" => gettext("Off (empty)"), "on" => gettext("Green"),
			"active" => gettext("Green, busy"),
			"sleep" => gettext("Green flash (asleep)"),
			"error" => gettext("Red (fault)"),
			"locate" => gettext("Blinking red (Locate)")];
		$slots = $status['slots'] ?? [];
		foreach ($slots as &$slot) {
			$slot['statetext'] = $states[$slot['state']] ?? $slot['state'];
			$slot['label'] = preg_replace('/^qm2\.(\d+) slot/', 'QM2 slot',
				$slot['label']);
		}
		return $slots;
	}

	/**
	 * Start or stop blinking a slot's LED. Only qnapd writes LEDs: this
	 * records the request in a file it watches, and it stops by itself.
	 */
	public function locate($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.locate");
		$ids = array_column($this->getSlots([], $context), "id");
		if (!in_array($params['id'], $ids, TRUE)) {
			throw new \OMV\Exception(sprintf(gettext("Unknown slot '%s'."),
				$params['id']));
		}
		$file = "/run/qnapd/locate.json";
		$requests = json_decode(@file_get_contents($file) ?: "{}", TRUE);
		$requests = array_filter(is_array($requests) ? $requests : [],
			function($until) { return $until > time(); });
		if ($params['enable']) {
			$requests[$params['id']] = time() + self::LOCATE_SECONDS;
		} else {
			unset($requests[$params['id']]);
		}
		if (!is_dir(dirname($file))) {
			mkdir(dirname($file), 0755, TRUE);
		}
		$tmp = $file . ".tmp";
		file_put_contents($tmp, json_encode((object)$requests));
		rename($tmp, $file);
	}

	/**
	 * Fan sensor map. qnapd reports the sensors of the NAS, its fan groups
	 * and the built-in map of each sensor (status "fanmap"); the user's
	 * own map is the "fanmap" setting (JSON {sensor: {fans, offset}}),
	 * used when "fanmapmode" is "custom". Edits start from the saved
	 * setting, not from the running daemon, so several edits before Apply
	 * add up.
	 */
	private function fanMapContext()
	{
		$status = $this->qnapd(["status", "--json"]);
		$map = $status['fanmap'] ?? null;
		$db = \OMV\Config\Database::getInstance();
		$config = $db->getAssoc("conf.service.qnap");
		$groups = [];
		foreach ($map['groups'] ?? [] as $group) {
			$groups[$group['id']] = $group['label'];
		}
		$present = [];
		foreach ($map['sensors'] ?? [] as $entry) {
			if (($entry['state'] ?? "") !== "missing") {
				$present[$entry['sensor']] = $entry;
			}
		}
		$custom = NULL;
		if (($config['fanmapmode'] ?? "builtin") === "custom") {
			$custom = $this->decodeFanMap($config['fanmap'] ?? "");
		}
		return ["status" => $status, "groups" => $groups,
			"present" => $present, "custom" => $custom,
			"model" => $map['model'] ?? NULL];
	}

	/**
	 * The map the saved settings give: {sensor: {fans, offset}} for every
	 * sensor of the NAS (built-in where the user's map does not list it)
	 * and every sensor the user's map lists.
	 */
	private function effectiveFanMap(array $ctx)
	{
		$result = [];
		foreach ($ctx['present'] as $id => $entry) {
			$result[$id] = $entry['builtin'];
		}
		foreach ($ctx['custom'] ?? [] as $id => $entry) {
			$result[$id] = ["fans" => array_values($entry['fans'] ?? []),
				"offset" => (int)($entry['offset'] ?? 0)];
		}
		return $result;
	}

	private function fanSensorLabel($id, array $status)
	{
		if ($id === "cpu") {
			return gettext("Processor");
		}
		// Drives map by place: where a drive sits sets which fans cool it.
		if ($id === "hdd") {
			return gettext("Disk bays");
		}
		if ($id === "ssd") {
			return gettext("SSD bays (2.5-inch)");
		}
		if ($id === "m2") {
			return gettext("M.2 slots");
		}
		// EC sensors are "Case N" in the order of the Status page.
		$n = 0;
		foreach ($status['rows'] ?? [] as $row) {
			if (($row['source'] ?? "") === "system") {
				$n++;
				if ($row['name'] === $id) {
					return sprintf(gettext("Case %d (%s)"), $n, $id);
				}
			}
		}
		return sprintf(gettext("Sensor %s"), $id);
	}

	private function fanGroupsText(array $fans, array $groups)
	{
		if (empty($fans)) {
			return gettext("No fan (critical limit only)");
		}
		$names = [];
		foreach ($groups as $id => $label) {
			if (in_array($id, $fans, TRUE)) {
				$names[] = $label;
			}
		}
		return implode(", ", $names);
	}

	private function fanGroupsKey(array $fans)
	{
		if (empty($fans)) {
			return "none";
		}
		sort($fans, SORT_NATURAL);
		return implode("+", $fans);
	}

	/**
	 * Rows for the Fan sensors page: one per sensor, with its fans, its
	 * offset and its state (built-in, changed, new or missing).
	 */
	public function getFanSensors($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$ctx = $this->fanMapContext();
		$map = $this->effectiveFanMap($ctx);
		$rows = [];
		foreach ($map as $id => $entry) {
			$present = isset($ctx['present'][$id]);
			$builtin = $present ? $ctx['present'][$id]['builtin'] : NULL;
			if (!$present) {
				$state = gettext("Missing: not on this NAS");
				$order = 0;
			} else if ($ctx['custom'] === NULL) {
				$state = gettext("Built-in");
				$order = 2;
			} else if (!array_key_exists($id, $ctx['custom'])) {
				$state = gettext("New: uses the built-in setting");
				$order = 1;
			} else if ($this->fanGroupsKey($entry['fans']) ===
					$this->fanGroupsKey($builtin['fans']) &&
					$entry['offset'] === $builtin['offset']) {
				$state = gettext("Built-in");
				$order = 2;
			} else {
				$state = gettext("Changed");
				$order = 2;
			}
			$value = $present ? ($ctx['present'][$id]['value'] ?? NULL) : NULL;
			$rows[] = [
				"id" => $id,
				"label" => $this->fanSensorLabel($id, $ctx['status']),
				"now" => is_numeric($value) ? sprintf("%s °C", $value) :
					($present ? gettext("No reading (asleep)") : "-"),
				"fans" => $this->fanGroupsText($entry['fans'], $ctx['groups']),
				"fanskey" => $this->fanGroupsKey($entry['fans']),
				"offset" => $entry['offset'],
				"offsettext" => $entry['offset'] > 0 ?
					sprintf(gettext("%d °C cooler"), $entry['offset']) : "-",
				"state" => $state,
				"missing" => !$present,
				"order" => $order,
			];
		}
		// Warnings first, then in qnapd's sensor order.
		usort($rows, function($a, $b) {
			return $a['order'] <=> $b['order'];
		});
		return $rows;
	}

	/**
	 * The choices for a sensor's fans: each fan group, each combination
	 * of groups, and "No fan".
	 */
	public function getFanChoices($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$ctx = $this->fanMapContext();
		$ids = array_keys($ctx['groups']);
		$result = [];
		$count = count($ids);
		for ($mask = 1; $mask < (1 << $count); $mask++) {
			$fans = [];
			for ($i = 0; $i < $count; $i++) {
				if ($mask & (1 << $i)) {
					$fans[] = $ids[$i];
				}
			}
			$result[] = ["key" => $this->fanGroupsKey($fans),
				"text" => $this->fanGroupsText($fans, $ctx['groups'])];
		}
		usort($result, function($a, $b) {
			return substr_count($a['key'], "+") <=> substr_count($b['key'], "+") ?:
				strcmp($a['text'], $b['text']);
		});
		$result[] = ["key" => "none",
			"text" => $this->fanGroupsText([], $ctx['groups'])];
		return $result;
	}

	/**
	 * Save a map as the user's own map, after a check that every fan
	 * group keeps at least one sensor of this NAS.
	 */
	private function saveFanMap(array $map, array $ctx)
	{
		foreach ($ctx['groups'] as $id => $label) {
			$used = FALSE;
			foreach ($map as $sensor => $entry) {
				if (isset($ctx['present'][$sensor]) &&
						in_array($id, $entry['fans'], TRUE)) {
					$used = TRUE;
					break;
				}
			}
			if (!$used) {
				throw new \OMV\Exception(sprintf(gettext(
					"The %s must have one sensor or more. Give a sensor to the %s, then try again."),
					$label, $label));
			}
		}
		return $this->setSubset(["fanmapmode" => "custom",
			"fanmap" => $this->encodeFanMap($map)]);
	}

	/**
	 * The fanmap setting is text, "sensor=fans:offset" joined by ";"
	 * (fans "pwm1+pwm7" or "none"): OMV reads a setting that looks like
	 * JSON as an object, not as text.
	 */
	private function encodeFanMap(array $map)
	{
		ksort($map, SORT_NATURAL);
		$items = [];
		foreach ($map as $id => $entry) {
			$items[] = sprintf("%s=%s:%d", $id,
				$this->fanGroupsKey($entry['fans']), $entry['offset']);
		}
		return implode(";", $items);
	}

	private function decodeFanMap($text)
	{
		$map = [];
		foreach (explode(";", (string)$text) as $item) {
			if (preg_match('/^([a-z0-9]+)=(none|pwm\d+(\+pwm\d+)*):(\d{1,2})$/',
					trim($item), $m)) {
				$map[$m[1]] = ["fans" => $m[2] === "none" ? [] :
					explode("+", $m[2]), "offset" => (int)$m[4]];
			}
		}
		return $map;
	}

	private function parseFanGroups($key, array $ctx)
	{
		if ($key === "none") {
			return [];
		}
		$fans = explode("+", $key);
		foreach ($fans as $fan) {
			if (!isset($ctx['groups'][$fan])) {
				throw new \OMV\Exception(sprintf(gettext(
					"This NAS has no fan group %s."), $fan));
			}
		}
		return $fans;
	}

	public function setFanSensor($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.setfansensor");
		$ctx = $this->fanMapContext();
		$map = $this->effectiveFanMap($ctx);
		if (!isset($map[$params['id']])) {
			throw new \OMV\Exception(sprintf(gettext(
				"This NAS has no sensor %s."), $params['id']));
		}
		// The form sends the offset as a number, or as text if unchanged.
		if (!preg_match('/^\d{1,2}$/', (string)$params['offset']) ||
				(int)$params['offset'] > 30) {
			throw new \OMV\Exception(gettext(
				"Counts cooler must be a whole number from 0 to 30."));
		}
		$map[$params['id']] = [
			"fans" => $this->parseFanGroups($params['fans'], $ctx),
			"offset" => (int)$params['offset']];
		return $this->saveFanMap($map, $ctx);
	}

	/**
	 * Remove a sensor that this NAS no longer has from the user's map.
	 */
	public function removeFanSensor($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.removefansensor");
		$ctx = $this->fanMapContext();
		if (isset($ctx['present'][$params['id']])) {
			throw new \OMV\Exception(gettext(
				"You can only remove a sensor that is missing. To stop a sensor from changing the fan speed, set its fans to 'No fan'."));
		}
		$map = $this->effectiveFanMap($ctx);
		unset($map[$params['id']]);
		return $this->saveFanMap($map, $ctx);
	}

	/**
	 * Go back to the model's built-in map. The user's map is deleted.
	 */
	public function resetFanMap($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		return $this->setSubset(["fanmapmode" => "builtin", "fanmap" => ""]);
	}

	/**
	 * The map as JSON text to share (GitHub issue, forum): the model, its
	 * board, the fan groups and each sensor. No serial numbers.
	 */
	public function exportFanMap($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$ctx = $this->fanMapContext();
		$info = $this->qnapd(["info", "--json"]);
		$sensors = [];
		foreach ($this->effectiveFanMap($ctx) as $id => $entry) {
			$sensors[$id] = ["fans" => $entry['fans'],
				"offset" => $entry['offset']];
		}
		// JSON with one line per sensor, short enough to read in an issue.
		$flags = JSON_UNESCAPED_SLASHES | JSON_UNESCAPED_UNICODE;
		$head = [
			"plugin" => "openmediavault-qnap",
			"model" => $ctx['model'],
			"mainboard" => $info['mainboard_model'] ?? NULL,
			"backplane" => $info['backplane_model'] ?? NULL,
			"fans" => (object)$ctx['groups'],
		];
		$lines = [];
		foreach ($head as $key => $value) {
			$lines[] = sprintf('  %s: %s', json_encode($key),
				json_encode($value, $flags));
		}
		$entries = [];
		foreach ($sensors as $id => $entry) {
			$entries[] = sprintf('    %s: %s', json_encode((string)$id),
				json_encode($entry, $flags));
		}
		$lines[] = "  \"sensors\": {\n" . implode(",\n", $entries) . "\n  }";
		return ["text" => "{\n" . implode(",\n", $lines) . "\n}"];
	}

	/**
	 * Use a map from exportFanMap as the user's own map. Sensors this NAS
	 * does not have stay in the map as "missing".
	 */
	public function importFanMap($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$this->validateMethodParams($params, "rpc.qnap.importfanmap");
		$ctx = $this->fanMapContext();
		$data = json_decode($params['text'], TRUE);
		if (!is_array($data)) {
			// Text copied with an older page can have HTML entities.
			$data = json_decode(html_entity_decode($params['text'],
				ENT_QUOTES | ENT_HTML5, "UTF-8"), TRUE);
		}
		if (!is_array($data) || !is_array($data['sensors'] ?? NULL)) {
			throw new \OMV\Exception(gettext(
				"This text is not a fan sensor map. Paste the full text that 'Copy map' gives."));
		}
		$model = $data['model'] ?? NULL;
		// Case does not count: a map copied while qnap8528 logged TS-453DMINI
		// still fits a box where it logs TS-453Dmini.
		$same = (is_string($model) && is_string($ctx['model'])) ?
			strcasecmp($model, $ctx['model']) === 0 :
			$model === $ctx['model'];
		if (!$same && !$params['othermodel']) {
			throw new \OMV\Exception(sprintf(gettext(
				"This map is for a %s. This NAS is a %s. To use the map, select 'Use a map from a different model'."),
				$model ?? gettext("unknown model"),
				$ctx['model'] ?? gettext("unknown model")));
		}
		$map = [];
		foreach ($data['sensors'] as $id => $entry) {
			if (!is_string($id) || !preg_match('/^[a-z0-9]+$/', $id) ||
					!is_array($entry)) {
				throw new \OMV\Exception(sprintf(gettext(
					"The map has an incorrect sensor: %s."), (string)$id));
			}
			$fans = $entry['fans'] ?? [];
			if (!is_array($fans)) {
				throw new \OMV\Exception(sprintf(gettext(
					"The map has incorrect fans for sensor %s."), $id));
			}
			$fans = array_values(array_filter($fans, "is_string"));
			$this->parseFanGroups($this->fanGroupsKey($fans), $ctx);
			$offset = (int)($entry['offset'] ?? 0);
			$map[$id] = ["fans" => $fans,
				"offset" => max(0, min(30, $offset))];
		}
		return $this->saveFanMap($map, $ctx);
	}

	/**
	 * Status page rows grouped by fan group: a heading row per group (its
	 * power, speed and the sensor that sets it now), then the sensors it
	 * follows; then sensors with no fan; then the other rows.
	 */
	public function getStatusGroups($params, $context)
	{
		$this->validateMethodContext($context, ["role" => OMV_ROLE_ADMINISTRATOR]);
		$status = $this->qnapd(["status", "--json"]);
		$rows = $this->friendlyRows($status['rows'] ?? [],
			$status['slots'] ?? []);
		return $this->groupRows($status, $rows, function($group, $fanRows) {
			$rpm = [];
			foreach ($fanRows as $fan) {
				if (is_numeric($fan['value'])) {
					$rpm[] = (int)$fan['value'];
				}
			}
			return [
				"group" => $group['label'], "label" => "",
				"value" => (is_numeric($group['duty']) ?
					sprintf("%d %%", $group['duty']) : "-") .
					(empty($rpm) ? "" : sprintf(", %s RPM",
						implode(" / ", array_map("number_format", $rpm)))),
				"note" => $group['nowtext'],
			];
		}, function($row, $note) {
			return ["group" => "", "label" => $row['label'],
				"value" => is_numeric($row['value']) ?
					sprintf("%s %s", $row['value'], $row['unit']) :
					(string)$row['value'],
				"note" => $note];
		});
	}

	/**
	 * Group rows by fan group (see getStatusGroups). $head builds a
	 * heading row from a group, $member a row from a temperature row and
	 * its note. Rows of other kinds (storage, QM2) follow at the end.
	 */
	private function groupRows(array $status, array $rows, callable $head,
		callable $member, $warnings = TRUE)
	{
		$groups = $status['fangroups'] ?? [];
		$labels = [];
		foreach ($groups as $group) {
			$labels[$group['id']] = $group['label'];
		}
		$temps = array_values(array_filter($rows, function($r) {
			return $r['type'] === "temperature" && isset($r['fans']);
		}));
		$byName = [];
		foreach ($temps as $row) {
			$byName[$row['name']] = $row;
		}
		$result = [];
		foreach ($groups as $group) {
			$now = $group['now'] ?? NULL;
			if ($now && isset($byName[$now['name']])) {
				$group['nowtext'] = sprintf(gettext("Set by %s at %s °C"),
					$byName[$now['name']]['label'], $now['value']);
			} else {
				$group['nowtext'] = gettext("Lowest power: no sensor is hot enough to make the fans go faster");
			}
			$fanRows = array_values(array_filter($rows, function($r) use ($group) {
				return $r['type'] === "fan" && in_array($r['name'],
					$group['fans'] ?? [], TRUE);
			}));
			$result[] = $head($group, $fanRows) + ["heading" => TRUE];
			foreach ($temps as $row) {
				if (!in_array($group['id'], $row['fans'], TRUE)) {
					continue;
				}
				$notes = [];
				$others = array_diff($row['fans'], [$group['id']]);
				if (!empty($others)) {
					$notes[] = sprintf(gettext("Also %s"), implode(", ",
						array_map(function($id) use ($labels) {
							return $labels[$id] ?? $id;
						}, $others)));
				}
				if (($row['offset'] ?? 0) > 0) {
					$notes[] = sprintf(gettext("Counts %d °C cooler"),
						$row['offset']);
				}
				$entry = $member($row, implode("; ", $notes));
				if ($entry !== NULL) {
					$result[] = $entry + ["heading" => FALSE];
				}
			}
		}
		$orphans = array_filter($temps, function($r) {
			return empty($r['fans']);
		});
		if (!empty($orphans)) {
			$result[] = $head(["label" => gettext("No fan"), "duty" => NULL,
				"fans" => [], "nowtext" => gettext("These sensors change no fan speed. At their critical limit, all fans go to full speed.")],
				[]) + ["heading" => TRUE];
			foreach ($orphans as $row) {
				$entry = $member($row, "");
				if ($entry !== NULL) {
					$result[] = $entry + ["heading" => FALSE];
				}
			}
		}
		// QM2 cards (their own fans) and storage, as before.
		foreach ($rows as $row) {
			if ($row['type'] === "storage" || ($row['source'] ?? "") ===
					"qm2") {
				$entry = $member($row, "");
				if ($entry !== NULL) {
					$result[] = array_merge($entry, ["heading" => TRUE,
						"group" => $row['kind']], $row['type'] === "storage" ?
						["label" => ""] : []);
				}
			}
		}
		foreach ($warnings ? ($status['fanmap']['warnings'] ?? []) : [] as
				$warning) {
			$result[] = ["group" => gettext("Warning"), "label" => "",
				"value" => $warning, "note" => "", "heading" => TRUE];
		}
		return $result;
	}

	private function setSubset($params)
	{
		$db = \OMV\Config\Database::getInstance();
		$object = $db->get("conf.service.qnap");
		$object->setAssoc($params);
		$db->set($object);
		return $object->getAssoc();
	}

	private function qnapd(array $args)
	{
		$cmd = new \OMV\System\Process(array_merge(["/usr/sbin/qnapd"], $args));
		$cmd->setQuiet(TRUE);
		// execute() throws on a non-zero exit status; the UI should show
		// "not loaded"/empty rows rather than an error dialog.
		try {
			$cmd->execute($output, $exitStatus);
		} catch (\Exception $e) {
			return [];
		}
		if (0 !== $exitStatus) {
			return [];
		}
		$result = json_decode(implode("", $output), TRUE);
		return is_array($result) ? $result : [];
	}
}
