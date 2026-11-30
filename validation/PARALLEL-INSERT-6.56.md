# Add effects in parallel from the grid

Choose a grid device in the directory and click **Add in Parallel**. The menu names the device and each available destination. It inserts the device in slot A, enables the row and opens the device editor.

- **Parallel rows** starts an independent chain from the grid input and uses the existing parallel mix.
- **Custom row mixer** splits after the selected source block and sends that signal to an unused row below. The original row retains its output settings. The inserted destination starts with only that tap as input and outputs to the row mixer.

Occupied and enabled rows are excluded. In Custom mode, rows with configured input, entry, gain, balance, channel, polarity, output or outgoing connections stay available for manual routing. Series and Dual Mono keep their existing topology. Saving the preset saves the branch through the existing grid and routing state.

Native Linux verification with JUCE 8.0.10 covered insert and recall, stale routing and preset guards, and matching audio before and after recall of the custom branch. A rendered reverb branch contributed to the output. The custom routing, routing modes, stateful effect routing and wire hit tests passed. The full headless layout review passed with 204 captures. The focused UI review exercised the insertion action and verified its selected destination. The screenshots show plate reverb fed by a tap after the cabinet.

- [2560 × 1440](parallel-branch/parallel-branch-2560.png)
- [822 × 600](parallel-branch/parallel-branch-822.png)

Run the native review with an output directory and `--parallel-only` for the focused captures. The snapshots exercise the same completion handler as the popup. Physical popup interaction, full-screen window management and Windows binary and installer gates remain pending.
