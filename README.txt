PROMPTBOX - TABLET USB DETECTION MILESTONE

This project preserves the original PromptBox graphics and font and adds a first real USB/ADB check.

BUILD
1. Upload every file and folder in this ZIP to the root of a GitHub repository.
2. Keep the .github/workflows/build.yml path exactly as shown.
3. Open the repository's Actions tab.
4. Select "Build PromptBox" and run the workflow (or push to main).
5. When it finishes, open the run and download the PromptBox-Windows artifact.
6. Inside the downloaded artifact is PromptBox.exe.

TABLET REQUIREMENTS
- Use a USB data cable, not a charge-only cable.
- Android USB debugging must be enabled and authorized for this laptop.
- If Android/Family Link/parental controls prevent enabling Developer options or USB debugging, do not try to bypass those controls. Ask the parent/guardian who manages them to enable it if they approve.

WHAT THIS MILESTONE DOES
- Bundles Google's Android Debug Bridge files into the EXE as resources.
- Extracts those files to the user's temporary folder when needed.
- Checks ADB device status when the Connect menu is selected.
- Shows whether no device is available, authorization is needed, or an ADB device is connected.

WHAT IT DOES NOT DO YET
- It does not show a live tablet screen preview.
- It does not operate tablet apps using AI.
- The Create/AI action remains the original placeholder. Those are later milestones.

The workflow downloads Android Platform-Tools from Google's official download endpoint during the build.
