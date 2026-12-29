#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.22","0.1"
"0.23","0.15"
"0.24","0.3"
"0.25","1.25"
"0.26","4.0"
"0.27","12.35"
"0.28","20.6"
"0.29","22.45"
"0.3","19.4"
"0.31","13.2"
"0.32","4.6"
"0.33","1.5"
"0.34","0.1"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (bmmm) [2000]"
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
