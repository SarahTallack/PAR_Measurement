# temp.py — scratch for 2a: one figure per unit (000_0, 000_1, …),
# each channel with two graphs side by side:
#   left : output vs ADC setting
#   right: % deviation from the line's own across-setting mean
# One figure per unit per intensity (default: intensity 10); lines = the selected lights.
# Sections: AS7341 and VEML3328 process (plots + flagging), then cross-unit
# comparison (value vs unit), spectral response, mean response with
# per-wavelength box plots, and across-settings box plots at the end.
# Assumes the notebook state up to and including Block 2 derived quantities:
#   as_cmp, as_settings, as_setting_ms / veml_cmp, veml_settings, veml_setting_ms,
#   AS7341_all_data_cols, VEML3328_all_data_cols,
#   AS7341_wavelengths, VEML3328_wavelengths, VEML3328_profile_cols,
#   light_order, light_colors, fig_path, save_csv

# ---- mean across settings, ignoring zero values -----------------------------
# copy the next line into the notebook to replace the current mean_across_settings line
as_cmp["mean_across_settings"] = as_cmp.groupby(["unit", "light", "intensity", "channel"])["value"].transform(lambda s: s[s > 0].mean())
# pct_dev recomputed here so the plots are right even before the notebook line is replaced
as_cmp["pct_dev"] = 100 * (as_cmp["value"] - as_cmp["mean_across_settings"]) / as_cmp["mean_across_settings"].replace(0, np.nan)

# ---- selection: use light_order / ["1", "4", "7", "10"] to process everything ----
LIGHTS = light_order                 # e.g. ["COOL_WHITE"]
INTENSITIES = ["10"]                 # e.g. ["1", "4", "7", "10"]

# ============================================================================
# AS7341 — per-intensity plot sets
# ============================================================================
cols = AS7341_all_data_cols

xlabels = [f"{s}\n{as_setting_ms[s]:.0f} ms" for s in as_settings]
x = range(len(as_settings))
light_handles = [Line2D([0], [0], color=light_colors[l], lw=2, label=l) for l in LIGHTS]

for intensity in INTENSITIES:
    for unit in sorted(as_cmp["unit"].unique()):
        fig, axes = plt.subplots(len(cols), 2, figsize=(13, 2.4 * len(cols)), squeeze=False, sharex=True)
        for r_i, ch in enumerate(cols):
            ax_val, ax_dev = axes[r_i]
            sub = as_cmp[(as_cmp.unit == unit) & (as_cmp.channel == ch) & (as_cmp.intensity == intensity)]
            for light in LIGHTS:
                s = sub[sub.light == light]
                if s.empty:
                    continue
                g = s.set_index("setting").reindex(as_settings)
                v = g["value"].where(g["value"] > 0)          # mask zeros for log axis
                d = g["pct_dev"].where(g["value"] > 0)        # same points as the output graph
                ax_val.plot(x, v, color=light_colors[light], lw=1)
                ax_dev.plot(x, d, color=light_colors[light], lw=1)
            ax_val.set_yscale("log")
            ax_val.set_ylabel(ch)
            ax_dev.axhline(0, color="k", lw=0.7, ls="--")
            if r_i == 0:
                ax_val.set_title("output vs ADC setting", fontsize=9)
                ax_dev.set_title("deviation from across-setting mean (%)", fontsize=9)
            for ax in (ax_val, ax_dev):
                ax.set_xticks(x)
                ax.set_xticklabels(xlabels, fontsize=7)
                ax.grid(alpha=0.3)
        axes[-1][0].set_xlabel("ADC setting")
        axes[-1][1].set_xlabel("ADC setting")
        fig.legend(handles=light_handles, loc="lower center", ncol=6, fontsize=8)
        fig.suptitle(f"AS7341 {unit} — output vs ADC setting and deviation from across-setting mean (intensity {intensity})")
        fig.tight_layout(rect=[0, 0.03, 1, 0.99])
        fig.savefig(fig_path(f"temp_AS7341_{unit}_int{intensity}_setting_vs_deviation.png", "AS7341"), dpi=150)
        plt.close(fig)

# ============================================================================
# AS7341 — discrepancy flagging across ADC settings — separate process
# For each channel series (unit / light / intensity), compare every setting's
# value against the OTHER values in the series (leave-one-out median, zeros
# excluded) and flag anything deviating more than DEV_THRESHOLD_PCT from them.
# ============================================================================
DEV_THRESHOLD_PCT = 15.0
# runs on all loaded combos; to restrict to the plot selection add:
#   dev = dev[dev.light.isin(LIGHTS) & dev.intensity.isin(INTENSITIES)]


def leave_one_out_median(s):
    s = s.where(s > 0)                                  # zeros excluded, like the mean
    return pd.Series([s.drop(i).median() for i in s.index], index=s.index)


dev = as_cmp.copy()
dev["ref_others"] = (dev.groupby(["unit", "light", "intensity", "channel"])["value"]
                     .transform(leave_one_out_median))
dev["dev_from_others_pct"] = 100 * (dev["value"] - dev["ref_others"]) / dev["ref_others"].replace(0, np.nan)
dev["abs_dev_from_others"] = dev["dev_from_others_pct"].abs()
dev["flag_type"] = np.where(dev["dev_from_others_pct"].isna(), "",
                            np.where(dev["value"] <= 0, "zero_reading",
                                     np.where(dev["abs_dev_from_others"] > DEV_THRESHOLD_PCT, "outlier", "")))

# other1_value / other2_value = two other values from this unit's series
# (first two settings after this row's, wrapping), one per column
dev["_ord"] = dev["setting"].map({s: i for i, s in enumerate(as_settings)})
series_key = ["unit", "light", "intensity", "channel"]


def other_values(g):
    g = g.sort_values("_ord")
    pairs = list(zip(g["setting"], g["value"]))
    out = []
    for i in range(len(pairs)):
        vals = [v for s, v in [p for j, p in enumerate(pairs) if j != i][:2]]
        out.append(vals + [np.nan] * (2 - len(vals)))
    return pd.DataFrame(out, index=g.index, columns=["other1_value", "other2_value"])


dev = dev.join(dev.groupby(series_key, group_keys=False).apply(other_values))
dev["n_zero_readings"] = dev.groupby(series_key)["flag_type"].transform(lambda s: (s == "zero_reading").sum())
dev["n_outliers"] = dev.groupby(series_key)["flag_type"].transform(lambda s: (s == "outlier").sum())
flags = dev[dev["flag_type"] != ""].copy()

flag_detail = flags[["unit", "light", "intensity", "channel", "n_zero_readings", "n_outliers",
                     "value", "other1_value", "other2_value", "setting", "t_int_ms"]]
flag_summary = (dev.groupby(["unit", "light", "intensity", "channel"])
                .agg(n_settings=("flag_type", "count"),
                     n_zero_readings=("flag_type", lambda s: (s == "zero_reading").sum()),
                     n_outliers=("flag_type", lambda s: (s == "outlier").sum()),
                     max_abs_dev_pct=("abs_dev_from_others", "max"))
                .reset_index())
flagged_series = flag_summary[(flag_summary["n_zero_readings"] + flag_summary["n_outliers"]) > 0]
flagged_series = flagged_series.sort_values("max_abs_dev_pct", ascending=False)

print(f"{len(flagged_series)} series with flagged settings "
      f"(threshold {DEV_THRESHOLD_PCT}% vs the other values in the series; "
      f"{int(flag_summary['n_outliers'].sum())} outliers, "
      f"{int(flag_summary['n_zero_readings'].sum())} zero readings)")
display(flagged_series)
display(flag_detail.sort_values(["unit", "light", "intensity", "channel", "setting"]))

save_csv(flag_detail, "temp_AS7341_flagged_settings.csv", "AS7341")
save_csv(flagged_series, "temp_AS7341_flagged_series.csv", "AS7341")

# ============================================================================
# VEML3328 — same process: per-intensity plot sets + discrepancy flagging
# (reuses leave_one_out_median and other_values from the AS7341 section)
# ============================================================================

# ---- mean across settings, ignoring zero values (VEML3328) ----
# equivalent replacement line for the notebook's VEML3328 mean_across_settings line
veml_cmp["mean_across_settings"] = veml_cmp.groupby(["unit", "light", "intensity", "channel"])["value"].transform(lambda s: s[s > 0].mean())
veml_cmp["pct_dev"] = 100 * (veml_cmp["value"] - veml_cmp["mean_across_settings"]) / veml_cmp["mean_across_settings"].replace(0, np.nan)

# ---- per-intensity plot sets ----
cols = VEML3328_all_data_cols
xlabels = [f"{s}\n{veml_setting_ms[s]:.0f} ms" for s in veml_settings]
x = range(len(veml_settings))
light_handles = [Line2D([0], [0], color=light_colors[l], lw=2, label=l) for l in LIGHTS]

for intensity in INTENSITIES:
    for unit in sorted(veml_cmp["unit"].unique()):
        fig, axes = plt.subplots(len(cols), 2, figsize=(13, 2.4 * len(cols)), squeeze=False, sharex=True)
        for r_i, ch in enumerate(cols):
            ax_val, ax_dev = axes[r_i]
            sub = veml_cmp[(veml_cmp.unit == unit) & (veml_cmp.channel == ch) & (veml_cmp.intensity == intensity)]
            for light in LIGHTS:
                s = sub[sub.light == light]
                if s.empty:
                    continue
                g = s.set_index("setting").reindex(veml_settings)
                v = g["value"].where(g["value"] > 0)          # mask zeros for log axis
                d = g["pct_dev"].where(g["value"] > 0)        # same points as the output graph
                ax_val.plot(x, v, color=light_colors[light], lw=1)
                ax_dev.plot(x, d, color=light_colors[light], lw=1)
            ax_val.set_yscale("log")
            ax_val.set_ylabel(ch)
            ax_dev.axhline(0, color="k", lw=0.7, ls="--")
            if r_i == 0:
                ax_val.set_title("output vs ADC setting", fontsize=9)
                ax_dev.set_title("deviation from across-setting mean (%)", fontsize=9)
            for ax in (ax_val, ax_dev):
                ax.set_xticks(x)
                ax.set_xticklabels(xlabels, fontsize=7)
                ax.grid(alpha=0.3)
        axes[-1][0].set_xlabel("ADC setting")
        axes[-1][1].set_xlabel("ADC setting")
        fig.legend(handles=light_handles, loc="lower center", ncol=6, fontsize=8)
        fig.suptitle(f"VEML3328 {unit} — output vs ADC setting and deviation from across-setting mean (intensity {intensity})")
        fig.tight_layout(rect=[0, 0.03, 1, 0.99])
        fig.savefig(fig_path(f"temp_VEML3328_{unit}_int{intensity}_setting_vs_deviation.png", "VEML3328"), dpi=150)
        plt.close(fig)

# ---- discrepancy flagging (same rules as AS7341) ----
dev = veml_cmp.copy()
dev["ref_others"] = (dev.groupby(["unit", "light", "intensity", "channel"])["value"]
                     .transform(leave_one_out_median))
dev["dev_from_others_pct"] = 100 * (dev["value"] - dev["ref_others"]) / dev["ref_others"].replace(0, np.nan)
dev["abs_dev_from_others"] = dev["dev_from_others_pct"].abs()
dev["flag_type"] = np.where(dev["dev_from_others_pct"].isna(), "",
                            np.where(dev["value"] <= 0, "zero_reading",
                                     np.where(dev["abs_dev_from_others"] > DEV_THRESHOLD_PCT, "outlier", "")))

dev["_ord"] = dev["setting"].map({s: i for i, s in enumerate(veml_settings)})
series_key = ["unit", "light", "intensity", "channel"]

dev = dev.join(dev.groupby(series_key, group_keys=False).apply(other_values))
dev["n_zero_readings"] = dev.groupby(series_key)["flag_type"].transform(lambda s: (s == "zero_reading").sum())
dev["n_outliers"] = dev.groupby(series_key)["flag_type"].transform(lambda s: (s == "outlier").sum())
flags = dev[dev["flag_type"] != ""].copy()

flag_detail = flags[["unit", "light", "intensity", "channel", "n_zero_readings", "n_outliers",
                     "value", "other1_value", "other2_value", "setting", "t_int_ms"]]
flag_summary = (dev.groupby(["unit", "light", "intensity", "channel"])
                .agg(n_settings=("flag_type", "count"),
                     n_zero_readings=("flag_type", lambda s: (s == "zero_reading").sum()),
                     n_outliers=("flag_type", lambda s: (s == "outlier").sum()),
                     max_abs_dev_pct=("abs_dev_from_others", "max"))
                .reset_index())
flagged_series = flag_summary[(flag_summary["n_zero_readings"] + flag_summary["n_outliers"]) > 0]
flagged_series = flagged_series.sort_values("max_abs_dev_pct", ascending=False)

print(f"VEML3328: {len(flagged_series)} series with flagged settings "
      f"(threshold {DEV_THRESHOLD_PCT}% vs the other values in the series; "
      f"{int(flag_summary['n_outliers'].sum())} outliers, "
      f"{int(flag_summary['n_zero_readings'].sum())} zero readings)")
display(flagged_series)
display(flag_detail.sort_values(["unit", "light", "intensity", "channel", "setting"]))

save_csv(flag_detail, "temp_VEML3328_flagged_settings.csv", "VEML3328")
save_csv(flagged_series, "temp_VEML3328_flagged_series.csv", "VEML3328")

# ============================================================================
# Cross-unit comparison — one figure per (light, intensity) input, per sensor
# x = the 6 units, one line per channel; value = mean across ADC settings
# (zeros excluded), so the figure shows how each channel's value changes
# from unit to unit under the same light input.
# ============================================================================
for name, df, ccols in [("AS7341", as_cmp, AS7341_all_data_cols),
                        ("VEML3328", veml_cmp, VEML3328_all_data_cols)]:
    unit_mean = (df.groupby(["unit", "light", "intensity", "channel"])["value"]
                 .agg(lambda s: s[s > 0].mean()).reset_index())
    units = sorted(unit_mean["unit"].unique())
    ch_colors = {ch: c for ch, c in zip(ccols, plt.cm.tab10.colors)}

    for light in LIGHTS:
        for intensity in INTENSITIES:
            fig, ax = plt.subplots(figsize=(9, 6))
            plotted = False
            for ch in ccols:
                s = unit_mean[(unit_mean.light == light) & (unit_mean.intensity == intensity)
                              & (unit_mean.channel == ch)]
                if s.empty:
                    continue
                y = s.set_index("unit").reindex(units)["value"]
                y = y.where(y > 0)                      # mask zeros for log axis
                ax.plot(range(len(units)), y, color=ch_colors[ch], lw=1, marker="o", ms=4, label=ch)
                plotted = True
            if not plotted:                             # e.g. IR at intensity 4 or 7
                plt.close(fig)
                continue
            ax.set_yscale("log")
            ax.set_xticks(range(len(units)))
            ax.set_xticklabels(units)
            ax.set_ylabel("mean value across settings (counts s$^{-1}$)")
            ax.set_title(f"{name} — channel values across units ({light} {intensity})")
            ax.grid(alpha=0.3)
            ax.legend(fontsize=8, title="channel", ncol=2)
            fig.tight_layout()
            fig.savefig(fig_path(f"temp_{name}_{light}_{intensity}_across_units.png", name), dpi=150)
            plt.close(fig)

# ============================================================================
# Spectral response across units — one figure per light input (colour),
# one subplot per intensity. x = channel peak wavelength, y = normalised
# response (each unit's channels divided by that unit's own max), all 6 units
# overlaid, so spectral shape can be compared unit to unit per input.
# ============================================================================
for name, df, prof_cols, wl_labels in [
        ("AS7341", as_cmp, AS7341_all_data_cols, AS7341_wavelengths),
        ("VEML3328", veml_cmp, VEML3328_profile_cols, VEML3328_wavelengths)]:
    # channels with a real peak wavelength (AS7341 Clear/NIR have none)
    wl_map = [(int(wl), ch) for ch, wl in zip(prof_cols, wl_labels) if wl.isdigit()]
    wls = [w for w, ch in wl_map]
    chans = [ch for w, ch in wl_map]

    resp = (df.groupby(["unit", "light", "intensity", "channel"])["value"]
            .agg(lambda s: s[s > 0].mean()).reset_index())   # mean across settings, zeros excluded

    for light in LIGHTS:
        intensities_present = [i for i in INTENSITIES
                               if not resp[(resp.light == light) & (resp.intensity == i)].empty]
        if not intensities_present:
            continue
        n = len(intensities_present)
        nrows, ncols = (1, n) if n <= 2 else (2, 2)   # 2x2 for 4 intensities, 1x2 for IR (1 and 10)
        fig, axes = plt.subplots(nrows, ncols, figsize=(5 * ncols, 5 * nrows), squeeze=False, sharey=True)
        for ax, intensity in zip(axes.flat, intensities_present):
            for unit in sorted(resp["unit"].unique()):
                u = resp[(resp.unit == unit) & (resp.light == light) & (resp.intensity == intensity)]
                u = u.set_index("channel").reindex(chans)["value"]
                peak = u.max()
                rel = u / peak if peak > 0 else u * np.nan
                ax.plot(wls, rel.where(rel > 0), lw=1, marker="o", ms=4, label=unit)
            ax.set_title(f"{light} {intensity}", fontsize=9)
            ax.set_xticks(wls)
            ax.set_xticklabels(wls, fontsize=7)
            ax.set_ylim(-0.05, 1.1)
            ax.grid(alpha=0.3)
            ax.set_xlabel("wavelength (nm)")
        for ax in axes.flat[len(intensities_present):]:
            ax.axis("off")
        for ax in axes[:, 0]:
            ax.set_ylabel("response / unit max")
        axes.flat[0].legend(fontsize=7, title="unit")
        fig.suptitle(f"{name} — spectral response across units ({light})")
        fig.tight_layout(rect=[0, 0, 1, 0.95])
        fig.savefig(fig_path(f"temp_{name}_{light}_spectral_across_units.png", name), dpi=150)
        plt.close(fig)

# ============================================================================
# Mean response across units + box plots — one figure per light input,
# subplot per intensity (2x2, 1x2 for IR), same layout as the spectral figure.
# Line = mean of the 6 units' normalised responses at each wavelength;
# box at each wavelength = spread of the units' values there
# (zeros excluded everywhere, as in the means above).
# ============================================================================
for name, df, prof_cols, wl_labels in [
        ("AS7341", as_cmp, AS7341_all_data_cols, AS7341_wavelengths),
        ("VEML3328", veml_cmp, VEML3328_profile_cols, VEML3328_wavelengths)]:
    wl_map = [(int(wl), ch) for ch, wl in zip(prof_cols, wl_labels) if wl.isdigit()]
    wls = [w for w, ch in wl_map]
    chans = [ch for w, ch in wl_map]

    resp = (df.groupby(["unit", "light", "intensity", "channel"])["value"]
            .agg(lambda s: s[s > 0].mean()).reset_index())   # mean across settings, zeros excluded
    units = sorted(resp["unit"].unique())
    wl_width = 0.6 * min(np.diff(wls)) if len(wls) > 1 else 20
    mean_handle = Line2D([0], [0], color="black", lw=1.5, marker="o", ms=4, label="mean across units")
    box_handle = Line2D([0], [0], marker="s", color="w", markerfacecolor="lightgrey",
                        label="spread across units")

    for light in LIGHTS:
        intensities_present = [i for i in INTENSITIES
                               if not resp[(resp.light == light) & (resp.intensity == i)].empty]
        if not intensities_present:
            continue
        n = len(intensities_present)
        nrows, ncols = (1, n) if n <= 2 else (2, 2)   # 2x2 for 4 intensities, 1x2 for IR (1 and 10)
        fig, axes = plt.subplots(nrows, ncols, figsize=(5 * ncols, 5 * nrows), squeeze=False, sharey=True)
        for ax, intensity in zip(axes.flat, intensities_present):
            prof = {}
            for unit in units:
                u = resp[(resp.unit == unit) & (resp.light == light) & (resp.intensity == intensity)]
                u = u.set_index("channel").reindex(chans)["value"]
                peak = u.max()
                prof[unit] = (u / peak if peak > 0 else u * np.nan).where(lambda s: s > 0)
            prof = pd.DataFrame(prof)                   # rows = channels, cols = units
            boxes, pos = [], []
            for c, wl in enumerate(wls):
                v = prof.iloc[c].dropna().values
                if len(v):
                    pos.append(wl)
                    boxes.append(v)
            ax.boxplot(boxes, positions=pos, widths=wl_width, patch_artist=True,
                       boxprops=dict(facecolor="lightgrey"),
                       medianprops=dict(color="black"))
            ax.plot(wls, prof.mean(axis=1), color="black", lw=1.5, marker="o", ms=4)
            ax.set_title(f"{light} {intensity}", fontsize=9)
            ax.set_xticks(wls)
            ax.set_xticklabels(wls, fontsize=7)
            ax.set_ylim(-0.05, 1.1)
            ax.grid(alpha=0.3)
            ax.set_xlabel("wavelength (nm)")
        for ax in axes.flat[len(intensities_present):]:
            ax.axis("off")
        for ax in axes[:, 0]:
            ax.set_ylabel("response / unit max")
        axes.flat[0].legend(handles=[mean_handle, box_handle], fontsize=7)
        fig.suptitle(f"{name} — mean spectral response across units, spread per wavelength ({light})")
        fig.tight_layout(rect=[0, 0, 1, 0.95])
        fig.savefig(fig_path(f"temp_{name}_{light}_mean_spectral_box.png", name), dpi=150)
        plt.close(fig)

# ============================================================================
# Mean spectral response + box plots across SETTINGS — one figure per light
# input, subplot per intensity (2x2, 1x2 for IR), same layout as before.
# Box at each wavelength = variation across ADC settings (one point per
# setting: the across-unit mean there); line = mean across settings.
# Each unit's values are divided by that unit's own peak (its max across-channel
# across-setting mean), so magnitude changes with setting show in the box.
# ============================================================================
for name, df, prof_cols, wl_labels in [
        ("AS7341", as_cmp, AS7341_all_data_cols, AS7341_wavelengths),
        ("VEML3328", veml_cmp, VEML3328_profile_cols, VEML3328_wavelengths)]:
    wl_map = [(int(wl), ch) for ch, wl in zip(prof_cols, wl_labels) if wl.isdigit()]
    wls = [w for w, ch in wl_map]
    chans = [ch for w, ch in wl_map]

    mean_prof = (df.groupby(["unit", "light", "intensity", "channel"])["value"]
                 .agg(lambda s: s[s > 0].mean()).reset_index())
    peaks = (mean_prof[mean_prof.channel.isin(chans)]
             .groupby(["unit", "light", "intensity"])["value"].max().rename("peak").reset_index())
    d = df.merge(peaks, on=["unit", "light", "intensity"])
    d["rel"] = (d["value"] / d["peak"]).where(lambda s: s > 0)

    # one point per setting = across-unit mean at that setting
    per_setting = (d.groupby(["light", "intensity", "channel", "setting"])["rel"]
                   .mean().reset_index())

    wl_width = 0.6 * min(np.diff(wls)) if len(wls) > 1 else 20
    mean_handle = Line2D([0], [0], color="black", lw=1.5, marker="o", ms=4, label="mean across settings")
    box_handle = Line2D([0], [0], marker="s", color="w", markerfacecolor="lightgrey",
                        label="variation across settings")

    for light in LIGHTS:
        intensities_present = [i for i in INTENSITIES
                               if not per_setting[(per_setting.light == light) & (per_setting.intensity == i)].empty]
        if not intensities_present:
            continue
        n = len(intensities_present)
        nrows, ncols = (1, n) if n <= 2 else (2, 2)   # 2x2 for 4 intensities, 1x2 for IR (1 and 10)
        fig, axes = plt.subplots(nrows, ncols, figsize=(5 * ncols, 5 * nrows), squeeze=False, sharey=True)
        for ax, intensity in zip(axes.flat, intensities_present):
            boxes, pos, means = [], [], []
            for c, wl in enumerate(wls):
                v = per_setting[(per_setting.light == light) & (per_setting.intensity == intensity)
                                & (per_setting.channel == chans[c])]["rel"].dropna().values
                if len(v):
                    pos.append(wl)
                    boxes.append(v)
                    means.append(v.mean())
                else:
                    means.append(np.nan)
            ax.boxplot(boxes, positions=pos, widths=wl_width, patch_artist=True,
                       boxprops=dict(facecolor="lightgrey"),
                       medianprops=dict(color="black"))
            ax.plot(wls, means, color="black", lw=1.5, marker="o", ms=4)
            ax.set_title(f"{light} {intensity}", fontsize=9)
            ax.set_xticks(wls)
            ax.set_xticklabels(wls, fontsize=7)
            ax.set_ylim(-0.05, 1.1)
            ax.grid(alpha=0.3)
            ax.set_xlabel("wavelength (nm)")
        for ax in axes.flat[len(intensities_present):]:
            ax.axis("off")
        for ax in axes[:, 0]:
            ax.set_ylabel("response / unit peak")
        axes.flat[0].legend(handles=[mean_handle, box_handle], fontsize=7)
        fig.suptitle(f"{name} — mean spectral response, spread across ADC settings ({light})")
        fig.tight_layout(rect=[0, 0, 1, 0.95])
        fig.savefig(fig_path(f"temp_{name}_{light}_mean_spectral_box_settings.png", name), dpi=150)
        plt.close(fig)
