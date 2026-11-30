# Contributing to AKMenu-Next

Bug fixes, new features, documentation improvements, compatibility fixes, and other useful contributions are welcome. Please follow the guidelines below before submitting changes.

**Please ensure you have a decent understanding of Nintendo DS programming and C++ before contributing to this project.**

## Toolchain and compatibility

AKMenu-Next builds with **BlocksDS 1.25.0** on the Wonderful Toolchain. Follow the [build instructions](README.md#building-from-source) and use the BlocksDS libnds headers, picolibc, and SDK tools.

Keep build tools and dependencies within the BlocksDS and Wonderful environment. If devkitPro is also installed, check the build log for devkitPro tools, headers, or libraries before changing code to fix a build failure.

Use BlocksDS documentation and examples for SDK APIs. devkitPro's Calico and libnds 2.x are outside the supported build environment. Preserve existing hardware behaviour, especially ARM7/ARM9 communication, interrupts, startup, and loader hand-offs.

## Keep contributions focused

Please keep changes focused on the issue or feature being addressed. Avoid unnecessarily rewriting large portions of code, as this makes pull requests harder to review and may result in rejection.

AKMenu-Next runs on resource-constrained Nintendo DS hardware. New code should be mindful of CPU usage, memory consumption, binary size, and runtime overhead.

Existing code may contain platform-specific or legacy behaviour that looks unusual but exists for compatibility reasons. Please ensure you fully understand this code before removing or substantially rewriting it.

## AI Contribution Policy

AKMenu-Next **welcomes the thoughtful use of AI tools** when contributing to the project. However, we ask all contributors to follow two core principles, alongside our requirements for transparency, code quality, and compatibility.

### Never let an LLM speak for you

When maintainers read a comment, an issue, or a pull request from you, they want to know they are hearing your words. Grammar and spelling do not matter. What matters is real connection.

- All comments, issues, and pull request descriptions should be written in your own voice.
- We value clear, human communication over perfect grammar or spelling.
- Avoid copy-pasting AI-generated summaries that don't reflect your own understanding.

AI-generated summaries tend to be long-winded, dense, and often inaccurate. Simplicity is an art. The goal is not to sound impressive, but to communicate clearly to us so we know exactly what changes you have implemented and why.

### Never let an LLM think for you

Go ahead and use AI to explore the codebase, or to write the function or test you need. But the final step before contributing should always be understanding what it has written.

- Feel free to use AI tools to generate code or explore ideas.
- Only submit contributions you fully understand and can explain.
- Contributions should reflect your own reasoning and problem-solving.

Use AI to point you in the right direction, but always take personal responsibility. Do not quote an LLM in an issue or pull request. Maintainers want to know what you think.

Contributors remain fully responsible for the code they submit, regardless of whether it was written manually or with AI assistance. Please review AI-generated code carefully rather than assuming that generated code is correct.

This is particularly important when contributing to AKMenu-Next due to the hardware limitations of the Nintendo DS and the platform-specific behaviour of the existing codebase.

### Disclosure of AI assistance

**The use of AI to generate or substantially modify code submitted to this project must be disclosed.**

AI-assisted contributions must meet the same quality, compatibility, and review standards as other contributions.

Your disclosure in the pull request description should ideally explain:

- What AI was used to assist with.
- Which parts of the contribution were generated or substantially modified using AI.
- How you personally reviewed and tested the resulting changes.

**Pull requests containing AI-generated or substantially AI-modified code that do not disclose the use of AI may be rejected.**

### AI-generated audio and visual assets

Pull requests containing audio or visual assets generated or modified using generative AI will be rejected. We feel that AI coding and the generation of art, music and sound assets using AI are two different things and would like to keep the project free of the latter.

This includes, but is not limited to:

- Themes containing AI-generated or AI-modified visual assets.
- Icons.
- Artwork and illustrations.
- Background images.
- Background music (BGM).
- Sound effects.

This restriction does not prohibit the use of AI to assist with programming functionality relating to these assets, provided the other requirements of this policy are followed.

### Summary

- AI may be used to generate code or explore ideas.
- Comments, issues, and pull request descriptions must be written in your own voice.
- Contributions must be fully understood and explainable by the contributor.
- The use of AI to generate or substantially modify code must be disclosed.
- Contributors remain responsible for reviewing and testing their changes.
- AI-generated or AI-modified audio and visual assets are not accepted.
- All other contribution guidelines must still be followed.

Our aim is to ensure quality and maintain the joy of collaborating and communicating with real people.

## Licensing and permissions

Any third-party code or media assets included in contributions must be used with permission from the copyright holder, be in the public domain, or be covered by a compatible licence that permits their use and redistribution, such as an appropriate Creative Commons licence for media assets.

Please ensure all applicable licensing and attribution requirements are followed and provide details of the original source and licence where required.

For an example of this, you can check the themes that AKMenu-Next comes with, they all have a file stating the license of the music being used.

## Dependencies

Please avoid introducing unnecessary dependencies and use existing project functionality and dependencies where practical.

If a new dependency is required, please explain why and ensure it is compatible with the project's supported toolchain and Nintendo DS hardware.

## Testing

Please build and test your changes before submitting them. We will not accept pull requests where the changes have not been properly tested.

Emulators like melonDS & NO$GBA can be configured to run in DSi SD card mode and Flashcart DLDI mode to allow you to test every aspect of AKMenu-Next, so please make use of this. There are tutorials available online to configure both emulators for this purpose.

Changes affecting hardware-specific behaviour should ideally be tested on real hardware across all supported platforms where practical, including DSi, Flashcart, 3DS and Flashcart DSi mode via the DSpico.

## Pull requests

When opening a pull request, please include:

- A clear explanation in your own words of what was changed and why.
- Any relevant issue or problem the change addresses.
- Details of how the changes were tested, including anything you were unable to test.
- Disclosure of AI assistance where required.

Pull requests may be declined if they do not meet the requirements in this document.

## Questions

If you're unsure about an implementation, compatibility concern, testing, or any of the contribution requirements, feel free to ask us first.

This policy is based on the [Human Voice policy, version 1.0.0](https://ai-policy.dev/policies/human-voice/1.0.0) from 2026-09-23, with additional requirements specific to AKMenu-Next. Read more about this and other AI contribution policies on [ai-policy.dev](https://ai-policy.dev/).
