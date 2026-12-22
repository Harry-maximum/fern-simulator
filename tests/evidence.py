"""Cross-check numeric transcriptions. Separate calibration, proxy and baseline."""
import csv
import json
import math
from pathlib import Path

data=json.loads(Path("evidence/observations.json").read_text())
v=data["veitchii"]
night=v["night_net_loss_mmol_m2"]
counter=v["counterfactual_loss_mmol_m2"]
inferred=(counter-night)/(v["reported_gain_percent"]/100)+counter
assert abs(inferred-100.81)<.01
print(f"Veitchii reference: {night:.1f} mmol night loss; approximate inferred day net {inferred:.2f}")
folder=Path("build/reports")
with (folder/"proxy.csv").open() as f:
    predicted=list(csv.DictReader(f))
d=data["bifurcatum_desiccation"]
k=d["heldout"]
result={}
for key in ("PN","gs"):
    y=d[key]
    assert math.isclose(float(predicted[2][key]),y[2])
    assert math.isclose(float(predicted[0][key]),y[0])
    p=float(predicted[k][key])
    ref=y[0]+(y[-1]-y[0])*d["water_loss_fraction"][k]/d["water_loss_fraction"][-1]
    result[key]=dict(estimated_from_plot=y[k],model=p,linear=ref,
                     abs_error=abs(p-y[k]),linear_abs_error=abs(ref-y[k]))
    print(f"Proxy {key}: withheld {y[k]}, modeled {p:.3f}, linear {ref:.3f}")
d=data["bifurcatum_fluorescence"]
diff=[a-b for a,b in zip(d["fv_fm_withheld"],d["fv_fm_reference"])]
y=[d-diff[0] for d in diff]
err=[(y[i-1]+y[i+1])/2-y[i] for i in range(1,6)]
mae=sum(map(abs,err))/len(err)
rmse=math.sqrt(sum(e*e for e in err)/len(err))
assert abs(mae-.0139)<1e-6
result["fv_fm_baseline"]=dict(interpolation_mae=mae,interpolation_rmse=rmse,
                             week4_persistence_errors=[abs(v-y[4]) for v in y[5:]])
print(f"Fv/Fm proxy baseline MAE {mae:.4f} / RMSE {rmse:.5f}")
p=data["wandae_PN"]["PN"]
interaction=(p[2][3]-p[2][0])-(p[0][3]-p[0][0])
assert abs(interaction-3.6)<1e-8
result["wandae_interaction"]=interaction
result["iron_throne_genetic_or_growth_validation"]=None
(folder/"evidence.json").write_text(json.dumps(result,indent=2)+"\n")
