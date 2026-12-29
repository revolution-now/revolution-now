#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.26","0.05"
"0.27","0.1"
"0.28","0.2"
"0.29","0.8"
"0.3","2.8"
"0.31","5.85"
"0.32","10.55"
"0.33","17.25"
"0.34","21.45"
"0.35","17.0"
"0.36","13.5"
"0.37","7.5"
"0.38","2.4"
"0.39","0.45"
"0.4","0.05"
"0.41","0.05"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (bbmm) [2000]"
set key outside right
set grid
set xlabel "density"
set ylabel "frequency"
set key autotitle columnhead
set xrange [0:0.5]
set yrange [0:*]
plot for [col=2:*] $CSVData using 1:col with lines lw 3

set output
system sprintf( "eog --fullscreen '%s' >/dev/null 2>&1 &", outfile )
