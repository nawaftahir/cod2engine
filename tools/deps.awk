# Turns cl /showIncludes output into a make dependency file.
#   awk -v obj=build/obj/x.obj -v dir=build/cod2src/src -f deps.awk build/files.lst x.obj.log > x.obj.d
# cl prints the paths in any case and relative to its folder (dir); files.lst has the real names.
FNR == NR { real[tolower($0)] = $0; next }
/including file:/ {
	sub(/.*including file: */, ""); sub(/\r$/, ""); gsub(/\\/, "/"); f = tolower($0)
	if (!sub(/^.*\/cod2src\//, "build/cod2src/", f)) { if (f ~ /^([a-z]:)?\//) next; f = tolower(dir) "/" f }
	while (sub(/\/\.\//, "/", f)); gsub(/\/\/+/, "/", f)
	while (sub(/\/[^\/.][^\/]*\/\.\.\//, "/", f));
	if (f in real && !(f in seen)) { seen[f]; print obj ": " real[f]; print real[f] ":" }
}
