# ka_tilepack

This is currently a test project created primarily to validate and benchmark the [ka_tilecut](https://github.com/kononovarseniy/tilecut) library. It is in the early stages of development.

## Preparing data

You can use OSM data in protobuf format for the whole planet from [planet.openstreetmap.org](https://planet.openstreetmap.org/), or smaller regions from [download.geofabrik.de](https://download.geofabrik.de/index.html).

This data package uses WGS84 ([EPSG:4326](https://epsg.io/4326)) spatial reference system. To use data with this projects it needs to be converted to Mercator projection [EPSG:3857](https://epsg.io/3857).

Make shure ogr2ogr utility from GDAL is installed.

```sh
$ ogr2ogr --version
```

Convert `osm.pbf` to `SQLite` database. Building spatiaon index takes too long and we dont need it. Spatialite internal geometry format is not very space efficient, so we use WKB instead. Also we dont need any kind of metadata.
Currently project has no means of detecting invalid geometries. We will trust GDAL implementation.
```sh
$ ogr2ogr \
    -f SQLite -dsco METADATA=NO -dsco SPATIALITE=NO -dsco INIT_WITH_EPSG=NO \
    -lco FORMAT=WKB -lco SPATIAL_INDEX=NO \
    -t_srs EPSG:3857 \
    -skipinvalid \
    /path/to/output.db /path/to/input.osm.pbf
```

Alternatively you can use any other database with WKB geometries in Mercator projection.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## Data Attribution

This project uses data from OpenStreetMap. The data is made available under the Open Database License (ODbL) [https://opendatacommons.org/licenses/odbl/1.0/](https://opendatacommons.org/licenses/odbl/1.0/).

Please note:

- The MIT License of this project does not apply to any OpenStreetMap data used for processing, testing, or generated as a result.
- Any use of OSM data must comply with the OpenStreetMap Copyright and License terms.
