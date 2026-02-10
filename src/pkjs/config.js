module.exports = [
  {
    "type": "heading",
    "defaultValue": "Fit Face Settings"
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Profile"
      },
      {
        "type": "input",
        "messageKey": "Age",
        "label": "Age",
        "defaultValue": "30",
        "attributes": {
          "placeholder": "Enter your age",
          "type": "number"
        }
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Alerts"
      },
      {
        "type": "toggle",
        "messageKey": "VibrateOnZoneChange",
        "label": "Vibrate on Zone Change",
        "defaultValue": true
      }
    ]
  },
  {
    "type": "section",
    "items": [
      {
        "type": "heading",
        "defaultValue": "Corner Layout"
      },
      {
        "type": "select",
        "messageKey": "CornerTopLeft",
        "label": "Top Left",
        "defaultValue": "0",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerTopRight",
        "label": "Top Right",
        "defaultValue": "1",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerBottomLeft",
        "label": "Bottom Left",
        "defaultValue": "2",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      },
      {
        "type": "select",
        "messageKey": "CornerBottomRight",
        "label": "Bottom Right",
        "defaultValue": "3",
        "options": [
          { "label": "Heart Rate", "value": "0" },
          { "label": "Zone Time", "value": "1" },
          { "label": "Steps", "value": "2" },
          { "label": "Distance", "value": "3" }
        ]
      }
    ]
  },
  {
    "type": "submit",
    "defaultValue": "Save Settings"
  }
];
