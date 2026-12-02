<h1><u><b>Micro Keyer</b></u></h1>

<div style="display: flex; gap: 10px; justify-content: space-between;">

  <img src="images/main.jpg" alt="Alt text" height="400">
  <img src="images/main2.jpg" alt="Alt text" height="400">
</div>
<div style="display: flex; gap: 10px; justify-content: space-between;">
  <img src="images/open screen.jpg" alt="Alt text" height="150">
  <img src="images/open front.jpg" alt="Alt text" height="150">
  <img src="images/open back.jpg" alt="Alt text" height="150">
  <img src="images/pcb front.jpg" alt="Alt text" height="150">
  <img src="images/pcb back.jpg" alt="Alt text" height="150">
</div>

<br>
<br>
The <b>Micro Keyer</b> is a small morse code keyer that can be used as a practice oscillator and computer keyer. It supports Iambic A, Iambic B, Ultimatic, straight key, and bug emulation keying modes. It also supports MIDI keying over USB as well as the ability to use it as a USB keyboard.
<br>
<br>

We will start selling the Micro Keyer on <a href="https://grilled-cheese-engineering.com" >grilled-cheese-engineering.com</a> soon. We will make both a kit and pre-assembled version availabe and the battery will also be optional. 

If you want to build it yourself then you can get the parts from <u><b><a href="https://www.digikey.com/en/mylists/list/3008QXFU2H">DigiKey</a></b></u>. You can also view the bill of materials <u><b><a href="https://grilled-cheese-engineering.github.io/micro-keyer/" >here</a></b></u>


<br>

<h2><u><b>Usage:</b></u></h2>
<ul>
<br>

<li>You can clear the decoded text by holding the knob down for 2 seconds.</li>
<li>Enter game mode by holding down the knob for 5 seconds. To return back to normal mode just turn the device off and back on agian.</li>

<br>
  <H3>Menu:</H3>
  You can reset any setting to the default by holding down the knob for 2 seconds while a setting is selected.
  <ul>
  <li><b>Speed</b>: Sending speed in words per minute.</li>
  <li><b>Tone</b>: Audio tone for sending in hetrz. (It may not sound exactly right on the built in buzzer compared to a real speaker.)</li>
  <li><b>Mode</b>:</li> <ol type="1">
   <li><b>Iambic A</b>: This is for a morse code paddle and it sends exactly what you are holding once the current element finishes being sent.</li>
   <li><b>Iambic B</b>: This is for a morse code paddle and it has a memory for what has been pressed. For example if the dit side is pressed during a dah and the paddle is relesed then it will send a dit once the dah finishes.</li>
   <li><b>Ultimatic</b>: This is for a morse code paddle and is similar to Iambic A but when holding both sides of the paddle it will continue to key whichever side was pressed most recently.</li>
   <li><b>Stright Key</b>: This can be used with a straight key/bug or it can be used with a paddle to emulate a cootie. It sends only when the key is being pressed.</li>
   <li><b>Bug Emu</b>: This is for using a paddle as a bug. It will automaticaly send dits at the set speed but the dah side will act as a straight key</li>
  </ol>
  <li><b>Reverse</b>: This reverses which side of the paddle is dit and which is dah.</li>
  <li><b>Mute</b>: This will mute the audio from both the built in buzzer and the head phone jack.</li>
  <li><b>Serial</b>: This will enable the ability to do computer keying over serial.</li>
  <li><b>HID</b>: This will enable the ability to use it as a USB keyboard.</li>
  <li><b>MIDI</b>: This will enable the ability to use it as a USB MIDI device.</li>
  <li><b>Dumb MIDI</b>: This disables some features and only puts out the paddle state over midi. (Experimental)</li>
  <li><b>Reset Settings</b>: This will reset all settings including the game high score to their default value</li>
  <li><b>About</b>: This will display information about the firmware version.</li>
  <li><b>Flash Firmware</b>: This puts the device into boot mode to allow for firmware flashing. It will appear on a computer as a USB mass storage device. To flash the firmware just copy the .UF2 firmware file onto it.</li>
  </ul>
  </ul>
<br>
<h2><u><b>Version Notes:</b></u></h2>
<ul>
  <li><h4><u><b>V1.0 Board:</b></u></h4> There is a problem with the V1.0 board where the display does not turn off when the device is turned off with the power switch. <h4><u><b>Fix:</b></u></h4>
      <ol type="1">
        <li>Do not solder the jumper pad that connects the display to power.</li> 
        <li>Connect a jumper wire between top leg of Q1 (3V) to the left side of the power switch.</li>  
        <li>Solder a wire from the center pin of the switch to the power pin on the display.</li> 
      </ol>
      <h5>(Note: the two side pins on the switch are not connected to anything so it is okay if the jumper wire is making contact with them.)</h5>
      <br>
      <img src="images/open back.jpg" alt="Alt text" height="150">
  </li>
    <li><h4><u><b>V1.2 Board:</b></u></h4> This version has not been ordered yet but it will have the following improvements:
      <ul>
        <li>Slightly shorter board.</li>
        <li>More sturdy 3.5mm jacks for the radio and keyer ports.</li>
      </ul>
      <br>
      <img src="images/v1.2kicad.png" alt="Alt text" height="150"><br>
  </li>
</ul>


