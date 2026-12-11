# Compare inter-sensor variability data — AS7341 & VEML3328
# Standalone script for VS Code:  python compare_isv.py
#
# Task 1: how does varying the ADC settings change the sensor output?
# Task 2: how do the sensors respond to each light input?
# Uses the processed _mean files (values already normalised to counts/s per unit gain).
# Writes figures (PNG) and summary tables (CSV) to
# <PAR_Measurement>/8. Data Processing/Figures/.
# Reference: "Data Clean-up and Preprocessing.ipynb"

from pathlib import Path

import pandas as pd
import numpy as np

import matplotlib
matplotlib.use("Agg")   # headless: figures are saved to disk, never shown
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D

# ---- Paths ----
PAR_BASE = Path(r"G:\My Drive\1. Masters\PAR_Measurement")
BASE_DIR = PAR_BASE / "7. Testing" / "Inter-sensor_Variability"
OUT_DIR = PAR_BASE / "8. Data Processing" / "Figures"
OUT_DIR.mkdir(parents=True, exist_ok=True)

# ---- Global vars ----
AS7341_all_data_cols = ["Ch1", "Ch2", "Ch3", "Ch4", "Ch5", "Ch6", "Ch7", "Ch8", "Clear", "NIR"]
VEML3328_all_data_cols = ["Red", "Green", "Blue", "Clear", "NIR"]

t_int_dict = {0: 50e-3,
              1: 100e-3,
              2: 200e-3,
              3: 400e-3}

AS7341_wavelengths = ["415", "445", "480", "515", "555", "590", "630", "680", "Clear", "NIR"]
VEML3328_profile_cols = ["Blue", "Green", "Clear", "Red", "NIR"]      # ordered by peak wavelength
VEML3328_wavelengths = ["470", "560", "590", "610", "825"]

light_order = ["BLUE", "GREEN", "RED", "COOL_WHITE", "WARM_WHITE", "IR"]
intensity_order = ["1", "4", "7", "10"]
light_inputs = [(l, i) for l in light_order for i in intensity_order if not (l == "IR" and i in ("4", "7"))]  # 22 combos

light_colors = {l: c for l, c in zip(light_order, plt.cm.tab10.colors[:6])}
intensity_linestyles = {"1": "-", "4": "--", "7": ":", "10": "-."}

SAT_COUNTS = 60000    # 16-bit ADC full scale is 65535
QUANT_COUNTS = 20     # below this counting noise dominates (>22% relative)


# ---- Helpers ----
def parse_name(p):
    parts = p.stem.split("_")                 # <sensor>_<unit>_<light>_<intensity>_mean
    sensor = parts[0]
    unit = f"{parts[1]}_{parts[2]}"
    light = "_".join(parts[3:-2])
    intensity = parts[-2]
    return sensor, unit, light, intensity


def setting_sort_key(sensor, s):
    if sensor == "AS7341":
        at, ast = s.split("/")
        return (round(2.78e-6 * (int(at) + 1) * (int(ast) + 1), 6), int(at))
    return (int(s[2:]),)


def save_csv(df, name):
    # round(6) kills float-representation tails (e.g. 787.9999999999999)
    df.round(6).to_csv(OUT_DIR / name, index=False)


def main():
    # ---- Load all _mean files into one long table ----
    rows = []
    for sensor in ["AS7341", "VEML3328"]:
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        for p in sorted((BASE_DIR / sensor).glob("*/*_mean.csv")):
            sensor_, unit, light, intensity = parse_name(p)
            df = pd.read_csv(p)
            for _, r in df.iterrows():
                if sensor == "AS7341":
                    setting = f"{int(r['ATIME'])}/{int(r['ASTEP'])}"
                    t_int = 2.78e-6 * (int(r["ATIME"]) + 1) * (int(r["ASTEP"]) + 1)
                else:
                    setting = f"IT{int(r['Int_Time'])}"
                    t_int = t_int_dict[int(r["Int_Time"])]
                for ch in cols:
                    rows.append({"sensor": sensor, "unit": unit, "light": light, "intensity": intensity,
                                 "setting": setting, "t_int_ms": t_int * 1e3, "channel": ch, "value": r[ch]})

    data = pd.DataFrame(rows)

    # ---- Exclude AS7341 very low integration times from all comparisons ----
    # The two 10 ms settings (5/599, 11/299) deviate from the pattern of the >=50 ms
    # settings (quantisation bias, all-zero rows) and are excluded per request.
    # VEML3328 is unaffected: its lowest setting is 50 ms and follows the pattern.
    EXCLUDE_BELOW_T_INT_MS = 50.0
    excl = (data["sensor"] == "AS7341") & (data["t_int_ms"] < EXCLUDE_BELOW_T_INT_MS)
    print(f"excluded {int(excl.sum())} rows at AS7341 t_int < {EXCLUDE_BELOW_T_INT_MS} ms "
          f"(settings 5/599 and 11/299) from comparisons")
    data = data[~excl].reset_index(drop=True)

    # setting order per sensor
    settings = {sensor: sorted(data.loc[data.sensor == sensor, "setting"].unique(),
                               key=lambda s: setting_sort_key(sensor, s))
                for sensor in ["AS7341", "VEML3328"]}
    setting_ms = {sensor: {s: round(float(data[(data.sensor == sensor) & (data.setting == s)]["t_int_ms"].iloc[0]), 1)
                           for s in settings[sensor]}
                  for sensor in settings}

    # ---- Derived quantities ----
    grp = data.groupby(["sensor", "unit", "light", "intensity", "channel"])["value"]
    data["mean_across_settings"] = grp.transform("mean")
    data["rel_to_mean"] = data["value"] / data["mean_across_settings"]
    data["pct_dev"] = 100 * (data["value"] - data["mean_across_settings"]) / data["mean_across_settings"]
    data.loc[data["mean_across_settings"] == 0, ["rel_to_mean", "pct_dev"]] = np.nan
    data["est_counts"] = data["value"] * data["t_int_ms"] / 1e3     # value = counts / (t_int x gain), gain = 1

    # =====================================================================
    # ---- Task 1: effect of ADC settings ----
    # =====================================================================

    # --- 1a. per unit per channel: response vs setting, one line per light input ---
    light_handles = [Line2D([0], [0], color=light_colors[l], lw=2, label=l) for l in light_order]
    int_handles = [Line2D([0], [0], color="grey", lw=2, linestyle=intensity_linestyles[i], label=f"intensity {i}")
                   for i in intensity_order]

    for sensor in ["AS7341", "VEML3328"]:
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        s_settings = settings[sensor]
        xlabels = [f"{s}\n{setting_ms[sensor][s]:.0f} ms" for s in s_settings]
        for unit in sorted(data.loc[data.sensor == sensor, "unit"].unique()):
            fig, axes = plt.subplots(len(cols), 2, figsize=(13, 2.3 * len(cols)), squeeze=False)
            for r_i, ch in enumerate(cols):
                sub = data[(data.sensor == sensor) & (data.unit == unit) & (data.channel == ch)]
                for (light, intensity), g in sub.groupby(["light", "intensity"]):
                    g = g.set_index("setting").reindex(s_settings)
                    ax_abs, ax_rel = axes[r_i][0], axes[r_i][1]
                    v = g["value"].where(g["value"] > 0)             # mask zeros for log axis
                    ax_abs.plot(range(len(s_settings)), v, color=light_colors[light],
                                linestyle=intensity_linestyles[intensity], lw=1)
                    ax_rel.plot(range(len(s_settings)), g["rel_to_mean"], color=light_colors[light],
                                linestyle=intensity_linestyles[intensity], lw=1)
                axes[r_i][0].set_yscale("log")
                axes[r_i][0].set_ylabel(ch)
                axes[r_i][1].axhline(1.0, color="k", lw=0.7, ls="--")
                for ax in axes[r_i]:
                    ax.set_xticks(range(len(s_settings)))
                    ax.set_xticklabels(xlabels, fontsize=7)
                    ax.grid(alpha=0.3)
            axes[0][0].set_title(f"{sensor} {unit} — absolute (counts s$^{{-1}}$)")
            axes[0][1].set_title("value / own across-setting mean")
            fig.legend(handles=light_handles + int_handles, loc="lower center", ncol=10, fontsize=8)
            fig.tight_layout(rect=[0, 0.04, 1, 1])
            fig.savefig(OUT_DIR / f"task1_{sensor}_{unit}_settings.png", dpi=150)
            plt.close(fig)

    # --- 1b. % deviation from across-setting mean, per channel per setting ---
    summary_frames = []
    for sensor in ["AS7341", "VEML3328"]:
        sub = data[(data.sensor == sensor) & data["pct_dev"].notna()]
        per_unit = (sub.groupby(["unit", "channel", "setting", "t_int_ms"])["pct_dev"]
                    .agg(n="count", median="median", min="min", max="max").reset_index())
        pooled = (sub.groupby(["channel", "setting", "t_int_ms"])["pct_dev"]
                  .agg(n="count", median="median", min="min", max="max").reset_index())
        pooled.insert(0, "unit", "ALL")
        summ = pd.concat([per_unit, pooled], ignore_index=True)
        summ.insert(0, "sensor", sensor)
        summary_frames.append(summ)

        # plot: pooled median + min/max band, thin line per unit
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        s_settings = settings[sensor]
        xlabels = [f"{s}\n{setting_ms[sensor][s]:.0f} ms" for s in s_settings]
        fig, axes = plt.subplots(2, 5, figsize=(16, 7), sharex=True, sharey=True)
        for ax, ch in zip(axes.flat, cols):
            pooled_ch = pooled[pooled.channel == ch].set_index("setting").reindex(s_settings)
            ax.fill_between(range(len(s_settings)), pooled_ch["min"], pooled_ch["max"],
                            color="lightgrey", alpha=0.6, label="min–max (all units)")
            ax.plot(range(len(s_settings)), pooled_ch["median"], "k-", lw=2, label="median")
            for unit in sorted(sub["unit"].unique()):
                u = per_unit[(per_unit.unit == unit) & (per_unit.channel == ch)].set_index("setting").reindex(s_settings)
                ax.plot(range(len(s_settings)), u["median"], lw=0.8, alpha=0.7)
            ax.axhline(0, color="k", lw=0.7, ls="--")
            ax.set_title(ch)
            ax.set_xticks(range(len(s_settings)))
            ax.set_xticklabels(xlabels, fontsize=7)
            ax.grid(alpha=0.3)
        axes.flat[0].legend(fontsize=8)
        fig.suptitle(f"{sensor}: % deviation from across-setting mean (thin lines = per-unit medians)")
        fig.tight_layout(rect=[0, 0, 1, 0.96])
        fig.savefig(OUT_DIR / f"task1_{sensor}_pct_dev_vs_setting.png", dpi=150)
        plt.close(fig)

    save_csv(pd.concat(summary_frames, ignore_index=True), "task1_pct_dev_summary.csv")

    # --- 1c. AS7341 equal-t_int pairs: ratio split B / split A ---
    as_data = data[data.sensor == "AS7341"].copy()
    pair_of = {}
    for s in settings["AS7341"]:
        at = int(s.split("/")[0])
        pair_ms = round(setting_ms["AS7341"][s], 1)
        pair_of.setdefault(pair_ms, []).append((at, s))
    pair_map = {ms: [s for _, s in sorted(v)] for ms, v in pair_of.items()}   # [split A, split B]

    ratio_rows = []
    # group by rounded pair key: raw t_int floats differ in last bits between the two splits
    as_data["pair_ms"] = as_data["setting"].map({s: ms for s, ms in setting_ms["AS7341"].items()})
    for (unit, light, intensity, channel, pair_ms), g in as_data.groupby(["unit", "light", "intensity", "channel", "pair_ms"]):
        sA, sB = pair_map[pair_ms]
        vals = dict(zip(g["setting"], g["value"]))
        vA, vB = vals[sA], vals[sB]
        ratio_rows.append({"unit": unit, "light": light, "intensity": intensity, "channel": channel,
                           "pair_ms": pair_ms, "split_a": sA, "split_b": sB,
                           "value_a": vA, "value_b": vB,
                           "ratio": vB / vA if vA > 0 else np.nan})
    ratios = pd.DataFrame(ratio_rows)
    save_csv(ratios, "task1_AS7341_split_ratios.csv")

    pair_ms_list = sorted(pair_map)
    ratio_summary = (ratios.groupby(["channel", "pair_ms"])["ratio"]
                     .agg(n="count", median="median", min="min", max="max").reset_index())
    ratio_summary["systematic_split_dependence"] = (ratio_summary["median"] - 1).abs() > 0.05
    save_csv(ratio_summary, "task1_AS7341_split_ratio_summary.csv")

    fig, axes = plt.subplots(2, 5, figsize=(15, 7), sharex=True, sharey=True)
    for ax, ch in zip(axes.flat, AS7341_all_data_cols):
        vals = [ratios[(ratios.channel == ch) & (ratios.pair_ms == ms)]["ratio"].dropna().values for ms in pair_ms_list]
        ax.boxplot(vals, showfliers=False)
        ax.axhline(1.0, color="k", lw=0.7, ls="--")
        ax.set_title(ch)
        ax.set_xticks(range(1, len(pair_ms_list) + 1))
        ax.set_xticklabels([f"{ms:.0f} ms" for ms in pair_ms_list], fontsize=8)
        ax.grid(alpha=0.3, axis="y")
    axes.flat[0].set_ylabel("split B / split A")
    fig.suptitle("AS7341: equal-t_int ATIME/ASTEP split ratios (1.0 = split-independent)")
    fig.tight_layout(rect=[0, 0, 1, 0.95])
    fig.savefig(OUT_DIR / "task1_AS7341_split_ratio_pairs.png", dpi=150)
    plt.close(fig)

    # --- 1d. failure regimes ---
    data["flag"] = ""
    data.loc[data["est_counts"] >= SAT_COUNTS, "flag"] = "saturation_risk"
    data.loc[(data["est_counts"] > 0) & (data["est_counts"] < QUANT_COUNTS), "flag"] = "quantisation_risk"
    flags = data[data["flag"] != ""].copy()
    save_csv(flags[["sensor", "unit", "light", "intensity", "channel", "setting", "t_int_ms",
            "value", "est_counts", "pct_dev", "flag"]], "task1_failure_flags.csv")

    for sensor in ["AS7341", "VEML3328"]:
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        s_settings = settings[sensor]
        cmap = plt.cm.tab10(np.linspace(0, 1, len(s_settings)))
        fig, axes = plt.subplots(2, 5, figsize=(16, 7), sharex=True, sharey=True)
        for ax, ch in zip(axes.flat, cols):
            sub = data[(data.sensor == sensor) & (data.channel == ch) & data["pct_dev"].notna()]
            for i, s in enumerate(s_settings):
                ss = sub[sub.setting == s]
                ax.scatter(ss["est_counts"], ss["pct_dev"], s=8, color=cmap[i], label=s, alpha=0.7)
            ax.set_xscale("log")
            ax.axhline(0, color="k", lw=0.7, ls="--")
            ax.axvline(QUANT_COUNTS, color="red", lw=0.7, ls=":")
            ax.axvline(SAT_COUNTS, color="red", lw=0.7, ls=":")
            ax.set_title(ch)
            ax.grid(alpha=0.3)
        axes.flat[0].set_ylabel("% dev from mean")
        axes.flat[len(cols) - 1].legend(fontsize=7, title="setting", ncol=2)
        for ax in axes[-1]:
            ax.set_xlabel("estimated raw counts (log)")
        fig.suptitle(f"{sensor}: % deviation vs signal level (red lines = quantisation / saturation thresholds)")
        fig.tight_layout(rect=[0, 0, 1, 0.95])
        fig.savefig(OUT_DIR / f"task1_{sensor}_counts_vs_dev.png", dpi=150)
        plt.close(fig)

    # =====================================================================
    # ---- Task 2: sensor response per light input ----
    # =====================================================================

    # response = mean of each file's normalised values across settings
    resp = (data.groupby(["sensor", "unit", "light", "intensity", "channel"])["value"]
            .agg(response="mean", sd_across_settings="std", n_settings="count").reset_index())
    save_csv(resp, "task2_response_matrix.csv")

    combo_labels = [f"{l}_{i}" for l, i in light_inputs]

    # --- 2a. response vs light input, one series per unit ---
    for sensor in ["AS7341", "VEML3328"]:
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        units = sorted(resp.loc[resp.sensor == sensor, "unit"].unique())
        fig, axes = plt.subplots(2, 5, figsize=(17, 8), sharex=True)
        for ax, ch in zip(axes.flat, cols):
            for unit in units:
                u = resp[(resp.sensor == sensor) & (resp.unit == unit) & (resp.channel == ch)]
                u = u.set_index(["light", "intensity"]).reindex(light_inputs)
                ax.plot(range(len(light_inputs)), u["response"], lw=1, marker="o", ms=3, label=unit)
            ax.set_title(ch)
            ax.grid(alpha=0.3)
            ax.tick_params(axis="x", labelrotation=90, labelsize=7)
            ax.set_xticks(range(len(light_inputs)))
            ax.set_xticklabels(combo_labels)
        axes.flat[0].set_ylabel("response (counts s$^{-1}$)")
        axes.flat[len(cols) - 1].legend(fontsize=8, title="unit")
        fig.suptitle(f"{sensor}: mean normalised response vs light input (mean across ADC settings)")
        fig.tight_layout(rect=[0, 0, 1, 0.95])
        fig.savefig(OUT_DIR / f"task2_{sensor}_response_by_light.png", dpi=150)
        plt.close(fig)

    # --- 2b. inter-sensor variability: CV across the 6 units ---
    cv = (resp.groupby(["sensor", "channel", "light", "intensity"])["response"]
          .agg(mean="mean", std="std").reset_index())
    cv["cv_pct"] = 100 * cv["std"] / cv["mean"]
    cv.loc[cv["mean"] == 0, "cv_pct"] = np.nan
    save_csv(cv, "task2_cv_summary.csv")

    for sensor in ["AS7341", "VEML3328"]:
        cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_all_data_cols
        mat = np.full((len(cols), len(light_inputs)), np.nan)
        for r_i, ch in enumerate(cols):
            for c_i, (l, i) in enumerate(light_inputs):
                v = cv[(cv.sensor == sensor) & (cv.channel == ch) & (cv.light == l) & (cv.intensity == i)]["cv_pct"]
                if len(v):
                    mat[r_i, c_i] = v.iloc[0]
        masked = np.ma.masked_invalid(mat)
        cmap = plt.cm.viridis.copy()
        cmap.set_bad("lightgrey")
        fig, ax = plt.subplots(figsize=(17, 0.7 * len(cols) + 2))
        im = ax.imshow(masked, aspect="auto", cmap=cmap, vmin=0)
        ax.set_xticks(range(len(light_inputs)))
        ax.set_xticklabels(combo_labels, rotation=90, fontsize=7)
        ax.set_yticks(range(len(cols)))
        ax.set_yticklabels(cols)
        for r_i in range(len(cols)):
            for c_i in range(len(light_inputs)):
                if not np.isnan(mat[r_i, c_i]):
                    ax.text(c_i, r_i, f"{mat[r_i, c_i]:.0f}", ha="center", va="center", fontsize=5.5,
                            color="white" if mat[r_i, c_i] > 15 else "black")
                else:
                    ax.text(c_i, r_i, "–", ha="center", va="center", fontsize=6, color="black")
        fig.colorbar(im, label="CV across 6 units (%)")
        ax.set_title(f"{sensor}: inter-sensor variability (CV %, – = no signal)")
        fig.tight_layout()
        fig.savefig(OUT_DIR / f"task2_{sensor}_cv_heatmap.png", dpi=150)
        plt.close(fig)

    # --- 2c. relative channel profiles per light input, units overlaid ---
    for sensor in ["AS7341", "VEML3328"]:
        prof_cols = AS7341_all_data_cols if sensor == "AS7341" else VEML3328_profile_cols
        wl_labels = AS7341_wavelengths if sensor == "AS7341" else VEML3328_wavelengths
        units = sorted(resp.loc[resp.sensor == sensor, "unit"].unique())
        fig, axes = plt.subplots(5, 5, figsize=(17, 15), sharex=True, sharey=True)
        for ax, (l, i) in zip(axes.flat, light_inputs):
            for unit in units:
                u = resp[(resp.sensor == sensor) & (resp.unit == unit) & (resp.light == l) & (resp.intensity == i)]
                u = u.set_index("channel").reindex(prof_cols)
                peak = u["response"].max()
                rel = u["response"] / peak if peak > 0 else u["response"] * np.nan
                ax.plot(range(len(prof_cols)), rel, lw=1, marker="o", ms=3, label=unit)
            ax.set_title(f"{l} {i}", fontsize=9)
            ax.set_xticks(range(len(prof_cols)))
            ax.set_xticklabels(wl_labels, fontsize=7)
            ax.set_ylim(-0.05, 1.1)
            ax.grid(alpha=0.3)
        for ax in axes.flat[len(light_inputs):]:
            ax.axis("off")
        axes.flat[0].set_ylabel("response / unit max")
        axes.flat[0].legend(fontsize=7, title="unit")
        fig.suptitle(f"{sensor}: relative channel profile per light input (peak wavelength labels, nm)")
        fig.tight_layout(rect=[0, 0, 1, 0.97])
        fig.savefig(OUT_DIR / f"task2_{sensor}_channel_profiles.png", dpi=150)
        plt.close(fig)

    # --- 2d. cross-sensor comparison on Clear and NIR ---
    cross = resp[resp.channel.isin(["Clear", "NIR"])].copy()
    save_csv(cross, "task2_clear_nir_cross_sensor.csv")
    fig, axes = plt.subplots(2, 1, figsize=(17, 9), sharex=True)
    tab20 = plt.cm.tab20(np.linspace(0, 1, 20))
    series = [(s, u) for s in ["AS7341", "VEML3328"] for u in sorted(resp.loc[resp.sensor == s, "unit"].unique())]
    for ax, ch in zip(axes, ["Clear", "NIR"]):
        for k, (s, u) in enumerate(series):
            sv = cross[(cross.sensor == s) & (cross.unit == u) & (cross.channel == ch)]
            sv = sv.set_index(["light", "intensity"]).reindex(light_inputs)
            ax.plot(range(len(light_inputs)), sv["response"], lw=1, marker="o", ms=3,
                    color=tab20[k], label=f"{s} {u}")
        ax.set_title(ch)
        ax.grid(alpha=0.3)
        ax.tick_params(axis="x", labelrotation=90, labelsize=7)
        ax.set_xticks(range(len(light_inputs)))
        ax.set_xticklabels(combo_labels)
    axes[0].set_ylabel("response (counts s$^{-1}$)")
    axes[1].set_ylabel("response (counts s$^{-1}$)")
    axes[0].legend(fontsize=7, ncol=6)
    fig.suptitle("AS7341 vs VEML3328: Clear and NIR response vs light input")
    fig.tight_layout(rect=[0, 0, 1, 0.95])
    fig.savefig(OUT_DIR / "task2_clear_nir_cross_sensor.png", dpi=150)
    plt.close(fig)

    # ---- Console summary ----
    print(f"outputs written to: {OUT_DIR}")
    print(f"\nTask 1 — % deviation from across-setting mean (pooled):")
    for sensor in ["AS7341", "VEML3328"]:
        pooled = summary_frames[0] if sensor == "AS7341" else summary_frames[1]
        pooled = pooled[pooled.unit == "ALL"]
        worst = pooled.loc[pooled["median"].abs().idxmax()]
        print(f"  {sensor}: worst channel/setting = {worst['channel']} {worst['setting']} "
              f"({worst['t_int_ms']:.0f} ms), median dev {worst['median']:+.1f}%")

    print(f"\nTask 1 — AS7341 split ratios (median of B/A):")
    for ms in pair_ms_list:
        r = ratio_summary[ratio_summary.pair_ms == ms]
        print(f"  {ms:.0f} ms pair: median ratio range across channels "
              f"[{r['median'].min():.3f}, {r['median'].max():.3f}], "
              f"channels flagged (>5% from 1): {int(r['systematic_split_dependence'].sum())}/{len(r)}")

    print(f"\nTask 1 — failure flags: {len(flags)} rows "
          f"(saturation {int((flags.flag == 'saturation_risk').sum())}, "
          f"quantisation {int((flags.flag == 'quantisation_risk').sum())})")
    for sensor in ["AS7341", "VEML3328"]:
        f = flags[flags.sensor == sensor]
        print(f"  {sensor}: {len(f)} flagged rows, est. counts range "
              f"[{f['est_counts'].min():.1f}, {f['est_counts'].max():.1f}]" if len(f) else f"  {sensor}: none")

    print(f"\nTask 2 — inter-sensor CV (pooled per sensor):")
    for sensor in ["AS7341", "VEML3328"]:
        c = cv[(cv.sensor == sensor) & cv["cv_pct"].notna()]
        print(f"  {sensor}: median CV {c['cv_pct'].median():.1f}%, "
              f"90th pct {c['cv_pct'].quantile(0.9):.1f}%, max {c['cv_pct'].max():.1f}% "
              f"({c.loc[c['cv_pct'].idxmax(), 'channel']} @ "
              f"{c.loc[c['cv_pct'].idxmax(), 'light']} {c.loc[c['cv_pct'].idxmax(), 'intensity']})")
    print("\ndone")


if __name__ == "__main__":
    main()
