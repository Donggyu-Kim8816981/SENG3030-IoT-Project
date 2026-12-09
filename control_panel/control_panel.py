"""
FILE          : control_panel.py
PROJECT       : SENG3030 Project Prototype - Control Panel
PROGRAMMERS   : Che-Ping Chien, Ritik Vyas
FIRST VERSION : 2026-12-08
DESCRIPTION   : Desktop control panel that tells our M5StickC devices which MQTT
                topics to subscribe to. It listens to every message on the
                class root topic, builds a list of topics that can be selected,
                and sends subscribe / unsubscribe control messages to a device.
                All broker settings, devices and default subscriptions come from
                config.json, so no topics are hardcoded.
"""

import json
import os
import queue
import sys
import time
import tkinter as tk
import uuid
from tkinter import messagebox, scrolledtext, ttk

import paho.mqtt.client as mqtt

# config file sits next to this script, unless a path is given on the command line
DEFAULT_CONFIG_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "config.json")

WINDOW_TITLE = "SENG3030 Control Panel"
WINDOW_SIZE = "1100x650"

# MQTT timing values
MQTT_KEEPALIVE_SECONDS = 60
RECONNECT_MIN_SECONDS = 1
RECONNECT_MAX_SECONDS = 30

# how often (ms) the GUI checks for events coming from the MQTT network thread
EVENT_POLL_MS = 100

LOG_HEIGHT_LINES = 8

# MQTT topic syntax
TOPIC_SEPARATOR = "/"
MULTI_LEVEL_WILDCARD = "#"
SINGLE_LEVEL_WILDCARD = "+"
QOS_AT_LEAST_ONCE = 1

# how payloads are shown in the topic tree
PREVIEW_MAX_CHARS = 60
TOPIC_TREE_COLUMNS = ("count", "value")

# last level of the control topics the devices listen to
SUBSCRIBE_COMMAND = "subscribe"
UNSUBSCRIBE_COMMAND = "unsubscribe"
# last level of the topic where a device reports its current subscriptions (retained)
SUBSCRIPTIONS_REPORT = "subscriptions"
# a report topic looks like <root>/<day>/<device>/subscriptions
REPORT_TOPIC_LEVELS = 4

# event names passed from the MQTT thread to the GUI thread
EVENT_CONNECTED = "connected"
EVENT_DISCONNECTED = "disconnected"
EVENT_MESSAGE = "message"


def load_config(path):
    """
    Function    : load_config()
    Description : reads the JSON configuration file
    Parameters  : str path - full path of the config file
    Return      : dict - the configuration values
    """
    with open(path, "r", encoding="utf-8") as config_file:
        return json.load(config_file)


def save_config(path, config):
    """
    Function    : save_config()
    Description : writes the configuration back to the JSON file
    Parameters  : str path - full path of the config file
                  dict config - the configuration values
    Return      : none
    """
    with open(path, "w", encoding="utf-8") as config_file:
        json.dump(config, config_file, indent=2)
        config_file.write("\n")


def payload_preview(payload):
    """
    Function    : payload_preview()
    Description : turns a message payload into a short line for the topic tree.
                  Binary data (such as audio bytes) is never decoded as text;
                  it is shown only as its size.
    Parameters  : bytes payload - the raw message
    Return      : str - the text to show
    """
    try:
        text = payload.decode("utf-8")
    except UnicodeDecodeError:
        return f"<{len(payload)} bytes>"

    if not all(ch.isprintable() or ch in "\r\n\t" for ch in text):
        return f"<{len(payload)} bytes>"

    text = " | ".join(text.splitlines())
    if len(text) > PREVIEW_MAX_CHARS:
        text = text[:PREVIEW_MAX_CHARS] + "..."
    return text


def validate_topic(topic, root_topic):
    """
    Function    : validate_topic()
    Description : checks that a topic filter is safe to send to a device:
                  not empty, inside the class root topic, and using wildcards
                  the way MQTT requires (# only as the whole last level,
                  + only as a whole level)
    Parameters  : str topic - the topic filter to check
                  str root_topic - the class root, e.g. SENG3030
    Return      : str - an error message, or None when the topic is valid
    """
    if not topic:
        return "Topic is empty."
    if topic != topic.strip():
        return "Topic must not start or end with spaces."
    if not topic.startswith(root_topic + TOPIC_SEPARATOR):
        return f"Topic must start with {root_topic}{TOPIC_SEPARATOR}"

    levels = topic.split(TOPIC_SEPARATOR)
    for index, level in enumerate(levels):
        if MULTI_LEVEL_WILDCARD in level:
            if level != MULTI_LEVEL_WILDCARD or index != len(levels) - 1:
                return f"'{MULTI_LEVEL_WILDCARD}' may only be used as the whole last level."
        if SINGLE_LEVEL_WILDCARD in level and level != SINGLE_LEVEL_WILDCARD:
            return f"'{SINGLE_LEVEL_WILDCARD}' must fill a whole level."
    return None


class MqttConnection:
    """
    Class       : MqttConnection
    Description : wraps the paho MQTT client. paho runs its network loop on its
                  own thread, so every callback only puts an event on a queue;
                  the GUI thread reads the queue and does the real work, because
                  tkinter must only be touched from the GUI thread.
    """

    def __init__(self, broker_config, event_queue):
        """
        Function    : __init__()
        Description : creates the paho client and sets up login, TLS and callbacks
        Parameters  : dict broker_config - the "broker" section of config.json
                      queue.Queue event_queue - where events for the GUI are placed
        Return      : none
        """
        self.broker_config = broker_config
        self.events = event_queue

        # a random suffix so two panels (or a restarted panel) never kick each other off
        client_id = f"control-panel-{broker_config['username']}-{uuid.uuid4().hex[:8]}"
        self.client = mqtt.Client(callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
                                  client_id=client_id)
        self.client.username_pw_set(broker_config["username"], broker_config["password"])
        if broker_config.get("use_tls", True):
            # uses the operating system's trusted root certificates (DigiCert for EMQX)
            self.client.tls_set()
        self.client.reconnect_delay_set(RECONNECT_MIN_SECONDS, RECONNECT_MAX_SECONDS)

        self.client.on_connect = self.on_connect
        self.client.on_disconnect = self.on_disconnect
        self.client.on_message = self.on_message

    def start(self):
        """
        Function    : start()
        Description : starts connecting in the background; paho keeps reconnecting
                      by itself if the connection drops
        Parameters  : none
        Return      : none
        """
        self.client.connect_async(self.broker_config["host"], int(self.broker_config["port"]),
                                  keepalive=MQTT_KEEPALIVE_SECONDS)
        self.client.loop_start()

    def stop(self):
        """
        Function    : stop()
        Description : disconnects cleanly and stops the network thread
        Parameters  : none
        Return      : none
        """
        self.client.disconnect()
        self.client.loop_stop()

    def is_connected(self):
        """
        Function    : is_connected()
        Description : tells whether the client is connected to the broker right now
        Parameters  : none
        Return      : bool - True when connected
        """
        return self.client.is_connected()

    def subscribe(self, topic):
        """
        Function    : subscribe()
        Description : subscribes the panel itself to a topic
        Parameters  : str topic - topic filter, wildcards allowed
        Return      : none
        """
        self.client.subscribe(topic, qos=QOS_AT_LEAST_ONCE)

    def publish(self, topic, payload, retain=False):
        """
        Function    : publish()
        Description : sends a message to the broker
        Parameters  : str topic - where to send it
                      str payload - the message text
                      bool retain - True to make the broker keep the message
        Return      : bool - True if the message was queued for sending
        """
        result = self.client.publish(topic, payload, qos=QOS_AT_LEAST_ONCE, retain=retain)
        return result.rc == mqtt.MQTT_ERR_SUCCESS

    def on_connect(self, client, userdata, flags, reason_code, properties):
        """
        Function    : on_connect()
        Description : paho callback (network thread) when the broker answers a connect
        Parameters  : paho callback arguments; reason_code tells success or failure
        Return      : none
        """
        if reason_code.is_failure:
            self.events.put((EVENT_DISCONNECTED, f"Connection refused: {reason_code}"))
        else:
            self.events.put((EVENT_CONNECTED, None))

    def on_disconnect(self, client, userdata, flags, reason_code, properties):
        """
        Function    : on_disconnect()
        Description : paho callback (network thread) when the connection is lost
        Parameters  : paho callback arguments; reason_code tells why
        Return      : none
        """
        self.events.put((EVENT_DISCONNECTED, f"Disconnected: {reason_code}"))

    def on_message(self, client, userdata, message):
        """
        Function    : on_message()
        Description : paho callback (network thread) for every received message.
                      The payload is kept as raw bytes because some topics
                      (e.g. mic/bytes) carry binary audio, not text.
        Parameters  : paho callback arguments; message holds topic and payload
        Return      : none
        """
        self.events.put((EVENT_MESSAGE, (message.topic, bytes(message.payload), message.retain)))


class ControlPanelApp:
    """
    Class       : ControlPanelApp
    Description : the main window of the control panel. Holds the configuration
                  and builds the user interface.
    """

    def __init__(self, root, config, config_path):
        """
        Function    : __init__()
        Description : stores the configuration and builds the window
        Parameters  : tk.Tk root - the main tkinter window
                      dict config - values loaded from config.json
                      str config_path - where the config was loaded from
        Return      : none
        """
        self.root = root
        self.config = config
        self.config_path = config_path

        self.root.title(WINDOW_TITLE)
        self.root.geometry(WINDOW_SIZE)

        self.status_text = tk.StringVar(value="Not connected")
        status_bar = tk.Label(self.root, textvariable=self.status_text, anchor="w",
                              relief="sunken", padx=6)
        status_bar.pack(side="bottom", fill="x")

        # activity log: connection changes and every control message sent
        self.log_box = scrolledtext.ScrolledText(self.root, height=LOG_HEIGHT_LINES, state="disabled")
        self.log_box.pack(side="bottom", fill="x", padx=6, pady=(0, 4))

        # left side: discovered topics, right side: device controls
        self.panes = ttk.PanedWindow(self.root, orient="horizontal")
        self.panes.pack(side="top", fill="both", expand=True, padx=6, pady=6)
        self.build_topic_tree()

        # device name -> topics the panel has told it to subscribe to
        self.tracked_subscriptions = {}
        # device name -> topics the device itself reported (None until it reports)
        self.reported_subscriptions = {}
        self.build_device_panel()

        # start talking to the broker; events come back through the queue
        self.events = queue.Queue()
        broker = self.config["broker"]
        self.set_status(f"Connecting to {broker['host']}:{broker['port']} as {broker['username']}...")
        self.mqtt = MqttConnection(broker, self.events)
        self.mqtt.start()

        self.root.protocol("WM_DELETE_WINDOW", self.on_close)
        self.root.after(EVENT_POLL_MS, self.process_events)

    def build_topic_tree(self):
        """
        Function    : build_topic_tree()
        Description : builds the left pane: a tree of every topic seen on the
                      class root topic, with message count and latest value, and
                      the "selected topic" box filled in when a row is clicked
        Parameters  : none
        Return      : none
        """
        frame = ttk.LabelFrame(self.panes, text=f"Topics seen on {self.config['root_topic']}/#")
        self.panes.add(frame, weight=3)

        self.topic_tree = ttk.Treeview(frame, columns=TOPIC_TREE_COLUMNS, selectmode="browse")
        self.topic_tree.heading("#0", text="Topic")
        self.topic_tree.heading("count", text="Messages")
        self.topic_tree.heading("value", text="Last value")
        self.topic_tree.column("#0", width=320)
        self.topic_tree.column("count", width=80, anchor="e", stretch=False)
        self.topic_tree.column("value", width=300)

        scrollbar = ttk.Scrollbar(frame, orient="vertical", command=self.topic_tree.yview)
        self.topic_tree.configure(yscrollcommand=scrollbar.set)

        # the topic that subscribe / unsubscribe will use; can also be typed by hand
        selected_row = ttk.Frame(frame)
        selected_row.pack(side="bottom", fill="x", padx=4, pady=4)
        ttk.Label(selected_row, text="Selected topic:").pack(side="left")
        self.selected_topic = tk.StringVar()
        ttk.Entry(selected_row, textvariable=self.selected_topic).pack(side="left", fill="x",
                                                                       expand=True, padx=(4, 0))

        scrollbar.pack(side="right", fill="y")
        self.topic_tree.pack(side="left", fill="both", expand=True)
        self.topic_tree.bind("<<TreeviewSelect>>", self.on_topic_selected)

        # full topic path of a node -> message count received on exactly that topic
        self.topic_counts = {}

    def ensure_topic_node(self, topic):
        """
        Function    : ensure_topic_node()
        Description : makes sure a tree row exists for the topic and for every
                      parent level above it. Each row's id is its full topic path.
        Parameters  : str topic - full topic, e.g. SENG3030/Friday/user/sensors/imu
        Return      : str - the tree id of the topic's row
        """
        levels = topic.split(TOPIC_SEPARATOR)
        parent = ""
        for depth in range(len(levels)):
            node_id = TOPIC_SEPARATOR.join(levels[:depth + 1])
            if not self.topic_tree.exists(node_id):
                self.topic_tree.insert(parent, "end", iid=node_id, text=levels[depth],
                                       values=("", ""), open=depth < 2)
            parent = node_id
        return parent

    def record_topic_message(self, topic, payload):
        """
        Function    : record_topic_message()
        Description : adds the topic to the tree (if new) and updates its count
                      and latest value
        Parameters  : str topic - topic the message came in on
                      bytes payload - raw message bytes
        Return      : none
        """
        node_id = self.ensure_topic_node(topic)
        self.topic_counts[topic] = self.topic_counts.get(topic, 0) + 1
        self.topic_tree.item(node_id, values=(self.topic_counts[topic], payload_preview(payload)))

    def on_topic_selected(self, event):
        """
        Function    : on_topic_selected()
        Description : fills in the selected topic when a tree row is clicked.
                      A branch selects everything below it (branch/#);
                      a leaf selects just that one topic.
        Parameters  : tk event (unused)
        Return      : none
        """
        selection = self.topic_tree.selection()
        if not selection:
            return
        node_id = selection[0]
        if self.topic_tree.get_children(node_id):
            self.selected_topic.set(node_id + TOPIC_SEPARATOR + MULTI_LEVEL_WILDCARD)
        else:
            self.selected_topic.set(node_id)

    def build_device_panel(self):
        """
        Function    : build_device_panel()
        Description : builds the right pane: device picker, subscribe and
                      unsubscribe buttons, and the device's subscription list
        Parameters  : none
        Return      : none
        """
        frame = ttk.LabelFrame(self.panes, text="Device control")
        self.panes.add(frame, weight=2)

        # device picker; editable so a device not in config.json can be typed in
        ttk.Label(frame, text="Device:").pack(anchor="w", padx=6, pady=(6, 0))
        self.device_name = tk.StringVar(value=self.config["devices"][0] if self.config["devices"] else "")
        self.device_picker = ttk.Combobox(frame, textvariable=self.device_name,
                                          values=self.config["devices"])
        self.device_picker.pack(fill="x", padx=6)
        self.device_picker.bind("<<ComboboxSelected>>", lambda event: self.refresh_device_view())
        self.device_picker.bind("<KeyRelease>", lambda event: self.refresh_device_view())

        # shows exactly where the control messages will go
        self.control_topic_text = tk.StringVar()
        ttk.Label(frame, textvariable=self.control_topic_text, foreground="gray").pack(anchor="w", padx=6)

        buttons = ttk.Frame(frame)
        buttons.pack(fill="x", padx=6, pady=6)
        ttk.Button(buttons, text="Subscribe to selected topic",
                   command=lambda: self.send_command(SUBSCRIBE_COMMAND, self.selected_topic.get())
                   ).pack(side="left", expand=True, fill="x")
        ttk.Button(buttons, text="Unsubscribe from selected topic",
                   command=lambda: self.send_command(UNSUBSCRIBE_COMMAND, self.selected_topic.get())
                   ).pack(side="left", expand=True, fill="x", padx=(4, 0))

        # the device's subscriptions
        self.subscription_source = tk.StringVar()
        ttk.Label(frame, textvariable=self.subscription_source).pack(anchor="w", padx=6, pady=(6, 0))
        self.subscription_list = tk.Listbox(frame, height=10)
        self.subscription_list.pack(fill="both", expand=True, padx=6)
        ttk.Button(frame, text="Unsubscribe from highlighted subscription",
                   command=self.unsubscribe_highlighted).pack(fill="x", padx=6, pady=6)

        # defaults from config.json: send them to the device, or replace them
        defaults = ttk.LabelFrame(frame, text="Defaults (config.json)")
        defaults.pack(fill="x", padx=6, pady=(0, 6))
        self.defaults_text = tk.StringVar()
        ttk.Label(defaults, textvariable=self.defaults_text, justify="left").pack(anchor="w", padx=6)
        default_buttons = ttk.Frame(defaults)
        default_buttons.pack(fill="x", padx=6, pady=6)
        ttk.Button(default_buttons, text="Send defaults to device",
                   command=self.send_defaults).pack(side="left", expand=True, fill="x")
        ttk.Button(default_buttons, text="Save current list as defaults",
                   command=self.save_defaults).pack(side="left", expand=True, fill="x", padx=(4, 0))

        self.refresh_device_view()

    def device_base(self, device):
        """
        Function    : device_base()
        Description : builds the base topic of a user, e.g. SENG3030/Friday/rvyas9611
        Parameters  : str device - the username
        Return      : str - the base topic
        """
        return TOPIC_SEPARATOR.join((self.config["root_topic"], self.config["day"], device))

    def control_topic(self, device, command):
        """
        Function    : control_topic()
        Description : builds the topic a control message is sent on:
                      <root>/<day>/<controller>/<device>/<command>
        Parameters  : str device - the device username
                      str command - SUBSCRIBE_COMMAND or UNSUBSCRIBE_COMMAND
        Return      : str - the control topic
        """
        return TOPIC_SEPARATOR.join((self.device_base(self.config["controller"]), device, command))

    def current_subscriptions(self, device):
        """
        Function    : current_subscriptions()
        Description : the best known subscription list of a device: what the
                      device reported, or what the panel sent if it never reported
        Parameters  : str device - the device username
        Return      : (list, bool) - the topics, and True if reported by the device
        """
        reported = self.reported_subscriptions.get(device)
        if reported is not None:
            return reported, True
        return self.tracked_subscriptions.get(device, []), False

    def refresh_device_view(self):
        """
        Function    : refresh_device_view()
        Description : redraws the control topic hint and the subscription list
                      for the device currently picked
        Parameters  : none
        Return      : none
        """
        device = self.device_name.get().strip()
        if device:
            self.control_topic_text.set("Sends to " + self.control_topic(device, "(un)" + SUBSCRIBE_COMMAND))
        else:
            self.control_topic_text.set("Pick or type a device name")

        topics, reported = self.current_subscriptions(device)
        if reported:
            self.subscription_source.set("Subscriptions (reported by device):")
        else:
            self.subscription_source.set("Subscriptions (sent by this panel, device has not reported):")

        self.subscription_list.delete(0, "end")
        for topic in topics:
            self.subscription_list.insert("end", topic)

        device_defaults = self.config.get("default_subscriptions", {}).get(device, [])
        if device_defaults:
            self.defaults_text.set("\n".join(device_defaults))
        else:
            self.defaults_text.set("(no defaults saved for this device)")

    def send_defaults(self):
        """
        Function    : send_defaults()
        Description : sends a subscribe message for every default topic of the
                      picked device that it is not already subscribed to
        Parameters  : none
        Return      : none
        """
        device = self.device_name.get().strip()
        device_defaults = self.config.get("default_subscriptions", {}).get(device, [])
        if not device_defaults:
            messagebox.showinfo(WINDOW_TITLE, f"No defaults saved for '{device}'.")
            return

        current, _ = self.current_subscriptions(device)
        for topic in device_defaults:
            if topic not in current:
                if not self.send_command(SUBSCRIBE_COMMAND, topic):
                    break

    def save_defaults(self):
        """
        Function    : save_defaults()
        Description : stores the picked device's current subscription list as its
                      defaults and writes config.json. A device typed in that is
                      not yet in the device list is added to it.
        Parameters  : none
        Return      : none
        """
        device = self.device_name.get().strip()
        if not device:
            messagebox.showwarning(WINDOW_TITLE, "Pick or type a device first.")
            return

        current, _ = self.current_subscriptions(device)
        self.config.setdefault("default_subscriptions", {})[device] = list(current)
        if device not in self.config["devices"]:
            self.config["devices"].append(device)
            self.device_picker.configure(values=self.config["devices"])

        try:
            save_config(self.config_path, self.config)
        except OSError as error:
            messagebox.showerror(WINDOW_TITLE, f"Could not save {self.config_path}:\n{error}")
            return
        self.log(f"Saved {len(current)} default subscription(s) for {device} to {self.config_path}")
        self.refresh_device_view()

    def send_command(self, command, topic):
        """
        Function    : send_command()
        Description : validates the topic and sends a subscribe or unsubscribe
                      control message to the picked device
        Parameters  : str command - SUBSCRIBE_COMMAND or UNSUBSCRIBE_COMMAND
                      str topic - the topic the device should (un)subscribe
        Return      : bool - True if the message was sent
        """
        device = self.device_name.get().strip()
        if not device:
            messagebox.showwarning(WINDOW_TITLE, "Pick or type a device first.")
            return False

        error = validate_topic(topic, self.config["root_topic"])
        if error:
            messagebox.showwarning(WINDOW_TITLE, f"Cannot send '{topic}':\n{error}")
            return False

        if not self.mqtt.is_connected():
            messagebox.showwarning(WINDOW_TITLE, "Not connected to the MQTT broker.")
            return False

        control_topic = self.control_topic(device, command)
        if not self.mqtt.publish(control_topic, topic):
            self.log(f"FAILED to send {command} {topic} to {device}")
            return False
        self.log(f"Sent {control_topic} <- {topic}")

        # remember what we asked for, in case the device does not report back
        tracked = self.tracked_subscriptions.setdefault(device, [])
        if command == SUBSCRIBE_COMMAND and topic not in tracked:
            tracked.append(topic)
        elif command == UNSUBSCRIBE_COMMAND and topic in tracked:
            tracked.remove(topic)
        self.refresh_device_view()
        return True

    def unsubscribe_highlighted(self):
        """
        Function    : unsubscribe_highlighted()
        Description : unsubscribes the picked device from the topic highlighted
                      in its subscription list
        Parameters  : none
        Return      : none
        """
        highlighted = self.subscription_list.curselection()
        if not highlighted:
            messagebox.showinfo(WINDOW_TITLE, "Highlight a subscription in the list first.")
            return
        self.send_command(UNSUBSCRIBE_COMMAND, self.subscription_list.get(highlighted[0]))

    def check_subscription_report(self, topic, payload):
        """
        Function    : check_subscription_report()
        Description : if the message is a device's subscription report
                      (<root>/<day>/<device>/subscriptions, one topic per line),
                      stores it as that device's real subscription list
        Parameters  : str topic - topic the message came in on
                      bytes payload - raw message bytes
        Return      : none
        """
        levels = topic.split(TOPIC_SEPARATOR)
        if (len(levels) != REPORT_TOPIC_LEVELS or levels[0] != self.config["root_topic"]
                or levels[1] != self.config["day"] or levels[3] != SUBSCRIPTIONS_REPORT):
            return

        try:
            text = payload.decode("utf-8")
        except UnicodeDecodeError:
            return
        device = levels[2]
        self.reported_subscriptions[device] = [line.strip() for line in text.splitlines() if line.strip()]
        if device == self.device_name.get().strip():
            self.refresh_device_view()

    def set_status(self, text):
        """
        Function    : set_status()
        Description : shows a line of text in the status bar
        Parameters  : str text - what to show
        Return      : none
        """
        self.status_text.set(text)

    def log(self, text):
        """
        Function    : log()
        Description : adds a time-stamped line to the activity log
        Parameters  : str text - the line to add
        Return      : none
        """
        self.log_box.configure(state="normal")
        self.log_box.insert("end", f"[{time.strftime('%H:%M:%S')}] {text}\n")
        self.log_box.see("end")
        self.log_box.configure(state="disabled")

    def process_events(self):
        """
        Function    : process_events()
        Description : runs on the GUI thread every EVENT_POLL_MS and handles all
                      events the MQTT thread has queued since the last run
        Parameters  : none
        Return      : none
        """
        while True:
            try:
                event, data = self.events.get_nowait()
            except queue.Empty:
                break

            if event == EVENT_CONNECTED:
                self.on_connected()
            elif event == EVENT_DISCONNECTED:
                self.set_status(f"{data} - retrying...")
                self.log(data)
            elif event == EVENT_MESSAGE:
                self.on_message(*data)

        self.root.after(EVENT_POLL_MS, self.process_events)

    def on_connected(self):
        """
        Function    : on_connected()
        Description : called on the GUI thread after every (re)connect
        Parameters  : none
        Return      : none
        """
        broker = self.config["broker"]
        self.set_status(f"Connected to {broker['host']} as {broker['username']}")
        self.log("Connected to broker")

        # listen to everything in the class so the topic list can be built;
        # done on every connect because subscriptions are lost when the connection drops
        listen_topic = self.config["root_topic"] + TOPIC_SEPARATOR + MULTI_LEVEL_WILDCARD
        self.mqtt.subscribe(listen_topic)
        self.log(f"Listening on {listen_topic}")

    def on_message(self, topic, payload, retained):
        """
        Function    : on_message()
        Description : called on the GUI thread for every received message
        Parameters  : str topic - topic the message came in on
                      bytes payload - raw message bytes
                      bool retained - True if this is a stored (retained) message
        Return      : none
        """
        self.record_topic_message(topic, payload)
        self.check_subscription_report(topic, payload)

    def on_close(self):
        """
        Function    : on_close()
        Description : disconnects from the broker and closes the window
        Parameters  : none
        Return      : none
        """
        self.mqtt.stop()
        self.root.destroy()


def main():
    """
    Function    : main()
    Description : loads the configuration and starts the control panel window
    Parameters  : none (optional command line argument: path to a config file)
    Return      : int - process exit code
    """
    config_path = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_CONFIG_PATH

    root = tk.Tk()
    try:
        config = load_config(config_path)
    except (OSError, json.JSONDecodeError) as error:
        root.withdraw()
        messagebox.showerror(WINDOW_TITLE, f"Could not load config file:\n{config_path}\n\n{error}")
        return 1

    ControlPanelApp(root, config, config_path)
    root.mainloop()
    return 0


if __name__ == "__main__":
    sys.exit(main())
