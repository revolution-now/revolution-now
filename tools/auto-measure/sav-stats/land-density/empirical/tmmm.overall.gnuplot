#!/usr/bin/env -S gnuplot -p
set datafile separator comma

$CSVData << EOF
"density","frequency"
"0.13","0.1"
"0.14","3.0"
"0.15","10.6"
"0.16","21.9"
"0.17","24.1"
"0.18","22.05"
"0.19","12.65"
"0.2","4.9"
"0.21","0.7"
EOF

outfile = system( "mktemp /tmp/gnuplot-XXXXXX.png" )

set term png size 1920,1200 font "Fira Sans,14"
set output outfile

set title "Overall Land Density (empirical) (tmmm) [2000]"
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
