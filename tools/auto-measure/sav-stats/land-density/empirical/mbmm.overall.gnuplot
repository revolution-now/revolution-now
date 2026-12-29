#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.23","0.1"
"0.24","0.45"
"0.25","1.8"
"0.26","4.25"
"0.27","11.15"
"0.28","19.85"
"0.29","21.4"
"0.3","19.3"
"0.31","12.9"
"0.32","6.25"
"0.33","2.1"
"0.34","0.25"
"0.35","0.2"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (mbmm) [2000]"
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
