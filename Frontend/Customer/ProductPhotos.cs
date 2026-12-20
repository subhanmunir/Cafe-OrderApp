// Maps dish names to tiles in the embedded menu photo sheets.

using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

public partial class CafeWindow
{
    readonly Dictionary<int, ImageSource> dishPhotos = new Dictionary<int, ImageSource>();
    BitmapImage menuPhotos, extraMenuPhotos;

    static readonly Dictionary<string, int> MenuPhotoOverrides = new Dictionary<string, int> {
        { "Chicken Bala Leg Piece", 1 }, { "Chicken Malai Boti 5 Pieces", 2 },
        { "Chicken Malai Boti 8 Pieces", 2 }, { "Chicken Reshmi Kebab", 3 },
        { "Chicken Seekh Kebab 4 Pieces", 3 }, { "Bread Slice", 6 },
        { "Chicken Cheese Roll Paratha", 25 }, { "Chicken Paratha", 25 }, { "Chicken Roll Paratha", 25 },
        { "Fried Omelette", 5 }, { "Omelette Cheese", 5 }, { "Chicken Zinger Burger", 8 },
        { "Hot Dog Cheese Burger", 47 }, { "Banana Bread", 38 }, { "Brownie", 9 },
        { "Chocolate Brownie", 9 }, { "Chocolate Chip Cake Slice", 10 }, { "Chocolate Eclair", 11 },
        { "Chocolate Mousse Large", 12 }, { "Cookies", 13 }, { "Cream Roll", 39 },
        { "Icing Cupcake", 15 }, { "Pastry", 39 }, { "Coffee", 16 }, { "Green Tea", 45 },
        { "Hot Chocolate", 46 }, { "Nes Ice Tea", 18 }, { "Nestea", 18 }, { "Loaded Fries", 20 },
        { "Apple Juice", 40 }, { "Carrot Juice", 41 }, { "Lemon Mint Juice", 42 },
        { "Peach Juice", 43 }, { "Pineapple Juice", 44 }, { "Pomegranate Juice", 22 },
        { "Chicken Cheese Croissant Sandwich", 27 },
        { "Apple Banana Shake", 48 }, { "Banana Oreo Shake", 49 }, { "Oreo Shake", 49 },
        { "Date Shake", 50 }, { "Cold Coffee Shake", 51 }, { "Mango Shake", 29 },
        { "Chicken Bread", 47 }, { "Chicken Cheese Patties", 39 }, { "Chicken Patties", 39 },
        { "Chicken Shashlik Stick", 0 }, { "Pizza Roll", 25 }, { "Roll", 25 },
        { "Chicken Biryani", 33 }, { "Pulao", 34 }, { "Chicken Curry", 35 },
        { "Roti", 36 }, { "Naan", 37 }
    };
    static readonly Dictionary<string, int> CategoryMenuPhotos = new Dictionary<string, int> {
        { "BBQ", 0 }, { "Breakfast", 4 }, { "Burger", 7 }, { "Dessert", 14 }, { "Drinks", 17 },
        { "Fries", 19 }, { "Juices", 21 }, { "Pasta", 23 }, { "Pizza", 24 }, { "Roll paratha", 25 },
        { "Sandwich", 26 }, { "Shakes", 28 }, { "Shawarma", 30 }, { "Snacks", 31 }, { "Wraps", 32 },
        { "Rice", 33 }, { "Curry", 35 }, { "Bread", 36 }
    };

    // Load the sheet from the executable's resources before the stream is disposed.
    static BitmapImage LoadMenuPhotoSheet(string name)
    {
        var bitmap = new BitmapImage();
        using (var stream = typeof(CafeWindow).Assembly.GetManifestResourceStream(name)) {
            bitmap.BeginInit();
            bitmap.StreamSource = stream;
            bitmap.CacheOption = BitmapCacheOption.OnLoad;
            bitmap.EndInit();
        }
        bitmap.Freeze();
        return bitmap;
    }

    // Use the dish photo when available, then fall back to a category photo or the café cover. Cache crops by tile.
    ImageSource DishPhoto(Dish dish)
    {
        int slot;
        if (!MenuPhotoOverrides.TryGetValue(dish.Name, out slot) &&
            !CategoryMenuPhotos.TryGetValue(dish.Category, out slot)) return photo;
        ImageSource preview;
        if (dishPhotos.TryGetValue(slot, out preview)) return preview;
        bool extra = slot >= 36;
        int tiles = extra ? 4 : 6;
        int tile = extra ? slot - 36 : slot;
        var sheet = extra
            ? (extraMenuPhotos ?? (extraMenuPhotos = LoadMenuPhotoSheet("menu-photos-extra.png")))
            : (menuPhotos ?? (menuPhotos = LoadMenuPhotoSheet("menu-photos.png")));
        int x = tile % tiles * sheet.PixelWidth / tiles;
        int y = tile / tiles * sheet.PixelHeight / tiles;
        var crop = new CroppedBitmap(sheet, new Int32Rect(x + 2, y + 2,
            sheet.PixelWidth / tiles - 4, sheet.PixelHeight / tiles - 4));
        crop.Freeze();
        dishPhotos.Add(slot, crop);
        return crop;
    }
}
