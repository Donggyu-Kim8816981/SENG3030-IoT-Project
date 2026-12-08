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
import sys
import tkinter as tk
from tkinter import messagebox

# config file sits next to this script, unless a path is given on the command line
DEFAULT_CONFIG_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "config.json")

WINDOW_TITLE = "SENG3030 Control Panel"
WINDOW_SIZE = "1100x650"


def load_config(path):
    """
    Function    : load_config()
    Description : reads the JSON configuration file
    Parameters  : str path - full path of the config file
    Return      : dict - the configuration values
    """
    with open(path, "r", encoding="utf-8") as config_file:
        return json.load(config_file)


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
