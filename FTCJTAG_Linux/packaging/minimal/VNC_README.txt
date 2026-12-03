VNC CLIPBOARD TRANSFER - Python 3.6 or newer, standard library only

What was compiled?
  libftcjtag.so: compiled Linux FTCJTAG port, stripped for deployment.
  libftd2xx.so: FTDI's downloaded Linux x86-64 D2XX 1.4.33 binary, unchanged.
The two libraries are restored as separate files; they are not linked/merged
into one .so. Only the text parts belonging to each library are joined.

1. On the server, create a working directory such as ~/ftcjtag_transfer.
2. Copy the entire restore_libraries.py file into that directory, keeping
   its filename. Save as plain UTF-8 text, not a Word/RTF document.
3. Copy each of the following complete text files through the VNC clipboard
   into a separate plain-text file with exactly the same name:

   libftcjtag.so.part001.txt
   libftd2xx.so.part001.txt
   libftd2xx.so.part002.txt
   libftd2xx.so.part003.txt
   libftd2xx.so.part004.txt

Each file is smaller than 50 KiB, including headers and line breaks. It uses
gzip plus Base64 to reduce copying. Copy the first header line through the
END BASE64 GZIP line. Blank lines, ordinary whitespace and CRLF line endings
are accepted. If the clipboard truncates a file, the script names the bad
or missing part; copy that file again. Smaller clipboard limits may require
pasting one file in several consecutive sections into the same text file.

4. In a terminal on the server:

   cd ~/ftcjtag_transfer
   python3 restore_libraries.py

Outputs:
   restored_libs/libftcjtag.so
   restored_libs/libftd2xx.so

The script verifies each copied part and both restored binary SHA-256 hashes
before reporting success. It validates both inputs before writing either
output, refuses to overwrite different existing files, and safely accepts
an identical previously restored file. No internet, root access or Python
packages are required. Both files are x86-64 Linux ELF shared libraries.

To select other directories:
   python3 restore_libraries.py --input-dir /path/to/text/files --output-dir /path/to/new/libs

For the application's runtime, both .so files may be placed together in a
project-local library directory. For example:
   LD_LIBRARY_PATH="$PWD/restored_libs" /path/to/jtag_app

FTCJTAG.h and WinTypes.h are already plain text and may be copied normally
if needed for the C application's build. Use the D2XX header/library pair
from the same package when directly using D2XX APIs.

Retain the LICENSES directory with these files. D2XX remains FTDI's binary
and is restricted to FTDI-based products. FTDI and libusb license notices
are included; text encoding does not change their terms. These transfer
files are prepared for the requested copy to your own server. The existing
verified driver installation is not overwritten. Hardware/DUT testing is
still pending.
