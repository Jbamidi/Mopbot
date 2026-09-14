from pathlib import Path
import configparser,json,subprocess
R=Path(__file__).resolve().parents[1];O=R/'output';D=O/'prusa';D.mkdir(exist_ok=True)
src=Path('C:/Program Files/Prusa3D/PrusaSlicer/resources/profiles/PrusaResearch.ini')
c=configparser.ConfigParser(interpolation=None,strict=False);c.read(src,encoding='utf-8')
def resolve(s):
 data={}; kind=s.split(':')[0]
 for parent in c[s].get('inherits','').split(';'):
  if parent.strip():data.update(resolve(kind+':'+parent.strip()))
 data.update(dict(c[s]));return data
selected=['printer:Original Prusa MK4 Input Shaper 0.4 nozzle','print:0.20mm STRUCTURAL @MK4IS 0.4','filament:Prusament PETG @PG']
merged={}
for s in selected:merged.update(resolve(s))
for key in ['inherits','renamed_from','alias','compatible_printers','compatible_printers_condition','compatible_prints','compatible_prints_condition','default_print_profile','default_filament_profile']:
 merged.pop(key,None)
merged.update({'perimeters':'4','fill_density':'25%','fill_pattern':'gyroid','top_solid_layers':'5','bottom_solid_layers':'5','brim_width':'5','brim_separation':'0.1','support_material':'1','support_material_auto':'1','support_material_threshold':'35','support_material_buildplate_only':'0','support_material_contact_distance':'0.25','support_material_interface_spacing':'0.3','support_material_style':'snug','skirts':'0','binary_gcode':'0','gcode_label_objects':'disabled'})
(D/'MK4_Prusament_PETG_V1.ini').write_text('# Flattened from installed PrusaSlicer 2.9.6 PrusaResearch presets. Review hardware before use.\n'+'\n'.join(f'{k} = {v}' for k,v in sorted(merged.items()))+'\n')
(D/'profile_sources.json').write_text(json.dumps({'source':str(src),'presets':selected,'settings':{k:merged.get(k) for k in ['nozzle_diameter','layer_height','first_layer_temperature','temperature','bed_temperature','first_layer_bed_temperature','perimeters','fill_density','bed_shape','max_print_height']}},indent=2))
print((D/'profile_sources.json').read_text())
